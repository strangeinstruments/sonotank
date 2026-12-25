#pragma once

#include "wave_engine.h"

#include <atomic>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace sonotank {

class AudioIO {
public:
    explicit AudioIO(WaveEngine& engine);
    ~AudioIO();

    AudioIO(const AudioIO&) = delete;
    AudioIO& operator=(const AudioIO&) = delete;

    // Starts the real-time physics + PipeWire audio thread.
    // If `headlessSilent` is true (e.g. automated tests), runs physics without opening audio hardware.
    void start(bool headlessSilent = false);
    void stop();

    void setMuted(bool m) { m_muted.store(m, std::memory_order_relaxed); }
    bool isMuted() const { return m_muted.load(std::memory_order_relaxed); }

    void setLiveInputRequested(bool req) { m_liveInputReq.store(req, std::memory_order_relaxed); }
    bool isLiveInputActive() const { return m_liveInputActive.load(std::memory_order_relaxed); }

    bool isAudioConnected() const { return m_audioConnected.load(std::memory_order_relaxed); }
    std::string statusMessage() const;

    // Live stereo WAV recording of the hydrophone output
    void startRecording();
    bool stopRecordingAndSave(const std::string& filePath);
    bool isRecording() const { return m_recording.load(std::memory_order_relaxed); }
    float recordedSeconds() const;

private:
    void threadMain(bool headlessSilent);
    void setStatus(const std::string& msg);

    WaveEngine& m_engine;
    std::thread m_thread;
    std::atomic<bool> m_running{false};
    std::atomic<bool> m_muted{false};
    std::atomic<bool> m_audioConnected{false};
    std::atomic<bool> m_liveInputReq{false};
    std::atomic<bool> m_liveInputActive{false};
    std::atomic<bool> m_recording{false};

    mutable std::mutex m_statusMutex;
    std::string m_status = "Initializing PipeWire audio...";

    mutable std::mutex m_recMutex;
    std::vector<float> m_recBuffer;
};

} // namespace sonotank
