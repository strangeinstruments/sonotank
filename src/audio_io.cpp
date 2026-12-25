#include "audio_io.h"

#include <pulse/error.h>
#include <pulse/simple.h>

#include <chrono>
#include <cstring>

namespace sonotank {

namespace {
constexpr int kBlockFrames = 512; // ~10.6 ms at 48 kHz
constexpr size_t kMaxRecSamples = 48000 * 2 * 60; // Cap at 60 seconds to bound RAM
}

AudioIO::AudioIO(WaveEngine& engine)
    : m_engine(engine)
{}

AudioIO::~AudioIO() {
    stop();
}

void AudioIO::start(bool headlessSilent) {
    if (m_running.exchange(true)) return;
    m_thread = std::thread(&AudioIO::threadMain, this, headlessSilent);
}

void AudioIO::stop() {
    if (!m_running.exchange(false)) return;
    if (m_thread.joinable()) {
        m_thread.join();
    }
}

void AudioIO::setStatus(const std::string& msg) {
    std::lock_guard<std::mutex> lock(m_statusMutex);
    m_status = msg;
}

std::string AudioIO::statusMessage() const {
    std::lock_guard<std::mutex> lock(m_statusMutex);
    return m_status;
}

void AudioIO::startRecording() {
    std::lock_guard<std::mutex> lock(m_recMutex);
    m_recBuffer.clear();
    m_recBuffer.reserve(48000 * 2 * 10);
    m_recording.store(true, std::memory_order_release);
}

bool AudioIO::stopRecordingAndSave(const std::string& filePath) {
    m_recording.store(false, std::memory_order_release);
    std::vector<float> copy;
    {
        std::lock_guard<std::mutex> lock(m_recMutex);
        copy.swap(m_recBuffer);
    }
    if (copy.empty()) return false;
    return WaveEngine::writeStereoWav(filePath, copy, WaveEngine::kAudioRate);
}

float AudioIO::recordedSeconds() const {
    std::lock_guard<std::mutex> lock(m_recMutex);
    return static_cast<float>(m_recBuffer.size()) / static_cast<float>(WaveEngine::kAudioRate * 2);
}

void AudioIO::threadMain(bool headlessSilent) {
    pa_simple* playStream = nullptr;
    pa_simple* recStream = nullptr;

    if (!headlessSilent) {
        pa_sample_spec ss{};
        ss.format = PA_SAMPLE_FLOAT32LE;
        ss.rate = WaveEngine::kAudioRate;
        ss.channels = 2;

        pa_buffer_attr attr{};
        attr.maxlength = static_cast<uint32_t>(-1);
        attr.tlength = static_cast<uint32_t>(kBlockFrames * 2 * sizeof(float) * 2);
        attr.prebuf = static_cast<uint32_t>(-1);
        attr.minreq = static_cast<uint32_t>(-1);

        int err = 0;
        playStream = pa_simple_new(
            nullptr, "Sonotank", PA_STREAM_PLAYBACK, nullptr,
            "Binaural Hydrophone", &ss, nullptr, &attr, &err
        );
        if (playStream) {
            m_audioConnected.store(true, std::memory_order_relaxed);
            setStatus("PipeWire 48 kHz Stereo");
        } else {
            m_audioConnected.store(false, std::memory_order_relaxed);
            setStatus(std::string("Audio unavailable (visual mode): ") + pa_strerror(err));
        }
    } else {
        m_audioConnected.store(false, std::memory_order_relaxed);
        setStatus("Offscreen visual mode");
    }

    std::vector<float> outBuf(static_cast<size_t>(kBlockFrames) * 2, 0.0f);
    std::vector<float> silentBuf(static_cast<size_t>(kBlockFrames) * 2, 0.0f);
    std::vector<float> inBuf(static_cast<size_t>(kBlockFrames) * 2, 0.0f);

    const auto blockDuration = std::chrono::microseconds(
        (kBlockFrames * 1000000LL) / WaveEngine::kAudioRate
    );

    while (m_running.load(std::memory_order_relaxed)) {
        const auto loopStart = std::chrono::steady_clock::now();

        // Manage optional PipeWire live input stream
        const bool wantIn = !headlessSilent && m_liveInputReq.load(std::memory_order_relaxed);
        if (wantIn && !recStream) {
            pa_sample_spec iss{};
            iss.format = PA_SAMPLE_FLOAT32LE;
            iss.rate = WaveEngine::kAudioRate;
            iss.channels = 1;
            pa_buffer_attr iattr{};
            iattr.maxlength = static_cast<uint32_t>(-1);
            iattr.fragsize = static_cast<uint32_t>(kBlockFrames * sizeof(float));
            int err = 0;
            recStream = pa_simple_new(
                nullptr, "Sonotank", PA_STREAM_RECORD, nullptr,
                "Tank Emitter Input", &iss, nullptr, &iattr, &err
            );
            if (recStream) {
                m_liveInputActive.store(true, std::memory_order_relaxed);
                setStatus("PipeWire 48 kHz Duplex (Live Mic)");
            } else {
                m_liveInputActive.store(false, std::memory_order_relaxed);
                m_liveInputReq.store(false, std::memory_order_relaxed);
                setStatus(std::string("Mic unavailable: ") + pa_strerror(err));
            }
        } else if (!wantIn && recStream) {
            pa_simple_free(recStream);
            recStream = nullptr;
            m_liveInputActive.store(false, std::memory_order_relaxed);
            if (playStream) setStatus("PipeWire 48 kHz Stereo");
        }

        const float* livePtr = nullptr;
        if (recStream) {
            int err = 0;
            if (pa_simple_read(recStream, inBuf.data(), static_cast<size_t>(kBlockFrames) * sizeof(float), &err) == 0) {
                livePtr = inBuf.data();
            } else {
                pa_simple_free(recStream);
                recStream = nullptr;
                m_liveInputActive.store(false, std::memory_order_relaxed);
                m_liveInputReq.store(false, std::memory_order_relaxed);
                setStatus("Mic stream disconnected");
            }
        }

        // Advance physical 2D FDTD acoustic solver
        m_engine.renderAudioBlock(outBuf.data(), kBlockFrames, livePtr);

        // Append to WAV recorder if active
        if (m_recording.load(std::memory_order_acquire)) {
            std::lock_guard<std::mutex> lock(m_recMutex);
            if (m_recBuffer.size() + outBuf.size() <= kMaxRecSamples) {
                m_recBuffer.insert(m_recBuffer.end(), outBuf.begin(), outBuf.end());
            } else {
                m_recording.store(false, std::memory_order_release);
            }
        }

        // Output to PipeWire or sleep to maintain real-time cadence
        if (playStream) {
            const float* toWrite = m_muted.load(std::memory_order_relaxed) ? silentBuf.data() : outBuf.data();
            int err = 0;
            if (pa_simple_write(playStream, toWrite, outBuf.size() * sizeof(float), &err) < 0) {
                pa_simple_free(playStream);
                playStream = nullptr;
                m_audioConnected.store(false, std::memory_order_relaxed);
                setStatus(std::string("PipeWire stream lost: ") + pa_strerror(err));
            }
        } else {
            const auto elapsed = std::chrono::steady_clock::now() - loopStart;
            if (elapsed < blockDuration) {
                std::this_thread::sleep_for(blockDuration - elapsed);
            }
        }
    }

    if (recStream) pa_simple_free(recStream);
    if (playStream) pa_simple_free(playStream);
}

} // namespace sonotank
