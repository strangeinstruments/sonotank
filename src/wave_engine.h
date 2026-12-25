#pragma once

#include <array>
#include <atomic>
#include <cstdint>
#include <mutex>
#include <string>
#include <vector>

namespace sonotank {

enum class CellMaterial : uint8_t {
    Medium = 0, // Open acoustic medium (air/water)
    Wall   = 1, // Rigid reflective barrier (brass/stone)
    Lens   = 2, // Refractive slow-speed medium (acrylic acoustic lens)
    Foam   = 3  // Anechoic absorbing foam
};

enum class EmitterMode : int {
    Tone  = 0, // Continuous pure sine wave
    Chord = 1, // Warm fifth + octave harmonic triad
    Pulse = 2, // Periodic acoustic ping (great for echoes)
    Sweep = 3, // Slow frequency sweep (finds cavity resonances)
    Pluck = 4, // Manual impulse only (click tank or press P)
    LiveInput = 5 // Live PipeWire microphone / audio input
};

enum class PresetId : int {
    DoubleSlit       = 0,
    ParabolicDish    = 1,
    WhisperingGallery = 2,
    AcousticLens     = 3,
    DopplerOrbit     = 4,
    HelmholtzCavity  = 5,
    OpenTank         = 6
};

struct VisualSnapshot {
    int width = 0;
    int height = 0;
    std::vector<float> pressure;
    std::vector<float> intensity;
    std::vector<uint8_t> material;
    float emitterX = 0.0f;
    float emitterY = 0.0f;
    float hydroX = 0.0f;
    float hydroY = 0.0f;
    float hydroAngle = 0.0f;
    float rmsL = 0.0f;
    float rmsR = 0.0f;
    std::array<float, 256> scopeL{};
    std::array<float, 256> scopeR{};
};

class WaveEngine {
public:
    static constexpr int kWidth = 160;
    static constexpr int kHeight = 116;
    static constexpr int kCells = kWidth * kHeight;
    static constexpr int kSimRate = 12000;   // 12 kHz internal FDTD step rate (~10-14 cell crisp wavelengths)
    static constexpr int kAudioRate = 48000; // 48 kHz PipeWire stereo output (4x upsample)
    static constexpr float kEarSpacing = 4.6f; // Binaural hydrophone capsule spacing (cells)

    WaveEngine();

    // Audio-thread block rendering: advances FDTD and produces stereo 48kHz float frames.
    // `liveInputMono` may be nullptr or contain `numFrames` samples at 48kHz.
    void renderAudioBlock(float* outStereo, int numFrames, const float* liveInputMono = nullptr);

    // GUI-thread snapshot for 60fps rendering without blocking audio thread.
    void copySnapshot(VisualSnapshot& out) const;

    // Presets & geometry editing
    void loadPreset(PresetId preset);
    void clearGeometry();
    void clearWaves();
    void pushUndoState();
    bool undo();
    bool redo();
    bool canUndo() const;
    bool canRedo() const;

    void paintBrush(float gx, float gy, float radius, CellMaterial mat);
    void paintLine(float x0, float y0, float x1, float y1, float radius, CellMaterial mat);
    void dropImpulse(float gx, float gy, float strength = 1.6f);

    // Interactive transducers
    void setEmitterPos(float gx, float gy);
    void setHydrophonePos(float gx, float gy);
    void setHydrophoneAngle(float radians);
    void getTransducers(float& ex, float& ey, float& hx, float& hy, float& hAngle) const;

    // Parameters (thread-safe atomics)
    void setPaused(bool p) { m_paused.store(p, std::memory_order_relaxed); }
    bool isPaused() const { return m_paused.load(std::memory_order_relaxed); }

    void setEmitterMode(EmitterMode m) { m_emitterMode.store(static_cast<int>(m), std::memory_order_relaxed); }
    EmitterMode emitterMode() const { return static_cast<EmitterMode>(m_emitterMode.load(std::memory_order_relaxed)); }

    void setFrequency(float hz);
    float frequency() const { return m_frequency.load(std::memory_order_relaxed); }

    void setGain(float g);
    float gain() const { return m_gain.load(std::memory_order_relaxed); }

    void setOrbitEnabled(bool en) { m_orbitEnabled.store(en, std::memory_order_relaxed); }
    bool orbitEnabled() const { return m_orbitEnabled.load(std::memory_order_relaxed); }

    void setAbsorbingEdges(bool absorb);
    bool absorbingEdges() const { return m_absorbingEdges.load(std::memory_order_relaxed); }

    // Serialization & WAV RIR export
    std::string exportChamberJson() const;
    bool importChamberJson(const std::string& jsonText, std::string* errOut = nullptr);

    // Computes a clean 1.5s stereo 48kHz Room Impulse Response of the current chamber
    // off-thread-safe (uses a cloned solver state) and writes a 16-bit PCM WAV file.
    bool exportRoomImpulseWav(const std::string& filePath, float durationSec = 1.5f) const;

    // Helper for writing any stereo float buffer as 48kHz 16-bit PCM WAV
    static bool writeStereoWav(const std::string& filePath, const std::vector<float>& interleavedStereo, int sampleRate = kAudioRate);

    // Offline single-step for unit tests
    void stepOnce(float injectSignal = 0.0f);
    float samplePressureAt(float gx, float gy) const;

private:
    void rebuildPhysicsArraysLocked();
    void stepPhysicsLocked(float injectSignal);
    float sampleBilinearLocked(const std::vector<float>& grid, float gx, float gy) const;

    mutable std::mutex m_mutex;

    // Wave pressure buffers
    std::vector<float> m_pPrev;
    std::vector<float> m_pCurr;
    std::vector<float> m_pNext;
    std::vector<float> m_intensity; // Exponential moving average of p^2

    // Material & derived FDTD coefficients
    std::vector<uint8_t> m_material;
    std::vector<float> m_c2;
    std::vector<float> m_damp;

    // Undo / Redo history of material grids
    std::vector<std::vector<uint8_t>> m_undoStack;
    std::vector<std::vector<uint8_t>> m_redoStack;

    // Transducer positions (smoothly interpolated on audio thread for real Doppler)
    float m_targetEx = 34.0f, m_targetEy = 52.0f;
    float m_currEx = 34.0f, m_currEy = 52.0f;
    float m_targetHx = 122.0f, m_targetHy = 52.0f;
    float m_currHx = 122.0f, m_currHy = 52.0f;
    float m_targetHAngle = 0.0f;
    float m_currHAngle = 0.0f;

    // Oscillator & orbit phases
    double m_phase = 0.0;
    double m_sweepPhase = 0.0;
    double m_orbitPhase = 0.0;
    int m_pulseCounter = 0;

    // 2x upsample state
    float m_prevOutL = 0.0f;
    float m_prevOutR = 0.0f;

    // Live metering & oscilloscope ring buffer
    float m_rmsL = 0.0f;
    float m_rmsR = 0.0f;
    std::array<float, 256> m_scopeL{};
    std::array<float, 256> m_scopeR{};
    int m_scopePos = 0;
    int m_scopeDecim = 0;

    // Atomic parameters
    std::atomic<bool> m_paused{false};
    std::atomic<int> m_emitterMode{static_cast<int>(EmitterMode::Tone)};
    std::atomic<float> m_frequency{330.0f};
    std::atomic<float> m_gain{0.55f};
    std::atomic<bool> m_orbitEnabled{false};
    std::atomic<bool> m_absorbingEdges{true};
};

} // namespace sonotank
