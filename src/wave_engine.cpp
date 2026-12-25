#include "wave_engine.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <fstream>
#include <sstream>

namespace sonotank {

namespace {
constexpr float kPi = 3.14159265358979323846f;
constexpr float kTwoPi = 6.28318530717958647692f;
constexpr float kC2Medium = 0.36f; // c = 0.60 cells/step -> λ = 0.6*12000/f (~11 cells at 650 Hz!)
constexpr float kC2Lens   = 0.11f; // Refractive index n ≈ sqrt(0.36/0.11) ≈ 1.81
constexpr float kAirDamp  = 0.9988f;
constexpr float kFoamDamp = 0.90f;
constexpr int   kEdgePml  = 10;
constexpr int   kMaxUndo  = 32;

inline float clampf(float v, float lo, float hi) {
    return std::max(lo, std::min(hi, v));
}

inline float softClip(float x) {
    // Smooth saturation prevents harsh digital clipping or resonant blowup
    return std::tanh(x);
}
} // namespace

WaveEngine::WaveEngine()
    : m_pPrev(kCells, 0.0f)
    , m_pCurr(kCells, 0.0f)
    , m_pNext(kCells, 0.0f)
    , m_intensity(kCells, 0.0f)
    , m_material(kCells, static_cast<uint8_t>(CellMaterial::Medium))
    , m_c2(kCells, kC2Medium)
    , m_damp(kCells, kAirDamp)
{
    loadPreset(PresetId::DoubleSlit);
}

void WaveEngine::setFrequency(float hz) {
    m_frequency.store(clampf(hz, 60.0f, 1800.0f), std::memory_order_relaxed);
}

void WaveEngine::setGain(float g) {
    m_gain.store(clampf(g, 0.0f, 1.0f), std::memory_order_relaxed);
}

void WaveEngine::setAbsorbingEdges(bool absorb) {
    m_absorbingEdges.store(absorb, std::memory_order_relaxed);
    std::lock_guard<std::mutex> lock(m_mutex);
    rebuildPhysicsArraysLocked();
}

void WaveEngine::rebuildPhysicsArraysLocked() {
    const bool absorb = m_absorbingEdges.load(std::memory_order_relaxed);
    for (int y = 0; y < kHeight; ++y) {
        for (int x = 0; x < kWidth; ++x) {
            const int idx = y * kWidth + x;
            const auto mat = static_cast<CellMaterial>(m_material[idx]);
            float c2 = kC2Medium;
            float dm = kAirDamp;

            if (mat == CellMaterial::Wall) {
                c2 = 0.0f;
                dm = 0.0f;
            } else if (mat == CellMaterial::Lens) {
                c2 = kC2Lens;
                dm = 0.9991f;
            } else if (mat == CellMaterial::Foam) {
                c2 = kC2Medium * 0.7f;
                dm = kFoamDamp;
            }

            if (absorb && mat != CellMaterial::Wall) {
                const int d = std::min({x, y, kWidth - 1 - x, kHeight - 1 - y});
                if (d < kEdgePml) {
                    const float t = static_cast<float>(kEdgePml - d) / static_cast<float>(kEdgePml);
                    dm = std::min(dm, kAirDamp - 0.11f * t * t);
                }
            } else if (!absorb && (x == 0 || y == 0 || x == kWidth - 1 || y == kHeight - 1)) {
                c2 = 0.0f;
                dm = 0.0f;
            }

            m_c2[idx] = c2;
            m_damp[idx] = dm;
        }
    }
}

void WaveEngine::pushUndoState() {
    std::lock_guard<std::mutex> lock(m_mutex);
    m_undoStack.push_back(m_material);
    if (static_cast<int>(m_undoStack.size()) > kMaxUndo) {
        m_undoStack.erase(m_undoStack.begin());
    }
    m_redoStack.clear();
}

bool WaveEngine::undo() {
    std::lock_guard<std::mutex> lock(m_mutex);
    if (m_undoStack.empty()) return false;
    m_redoStack.push_back(m_material);
    m_material = std::move(m_undoStack.back());
    m_undoStack.pop_back();
    rebuildPhysicsArraysLocked();
    return true;
}

bool WaveEngine::redo() {
    std::lock_guard<std::mutex> lock(m_mutex);
    if (m_redoStack.empty()) return false;
    m_undoStack.push_back(m_material);
    m_material = std::move(m_redoStack.back());
    m_redoStack.pop_back();
    rebuildPhysicsArraysLocked();
    return true;
}

bool WaveEngine::canUndo() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    return !m_undoStack.empty();
}

bool WaveEngine::canRedo() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    return !m_redoStack.empty();
}

void WaveEngine::clearWaves() {
    std::lock_guard<std::mutex> lock(m_mutex);
    std::fill(m_pPrev.begin(), m_pPrev.end(), 0.0f);
    std::fill(m_pCurr.begin(), m_pCurr.end(), 0.0f);
    std::fill(m_pNext.begin(), m_pNext.end(), 0.0f);
    std::fill(m_intensity.begin(), m_intensity.end(), 0.0f);
}

void WaveEngine::clearGeometry() {
    pushUndoState();
    std::lock_guard<std::mutex> lock(m_mutex);
    std::fill(m_material.begin(), m_material.end(), static_cast<uint8_t>(CellMaterial::Medium));
    rebuildPhysicsArraysLocked();
}

void WaveEngine::paintBrush(float gx, float gy, float radius, CellMaterial mat) {
    std::lock_guard<std::mutex> lock(m_mutex);
    const int r = std::max(1, static_cast<int>(std::ceil(radius)));
    const int cx = static_cast<int>(std::round(gx));
    const int cy = static_cast<int>(std::round(gy));
    const float r2 = radius * radius;

    for (int dy = -r; dy <= r; ++dy) {
        const int y = cy + dy;
        if (y < 1 || y >= kHeight - 1) continue;
        for (int dx = -r; dx <= r; ++dx) {
            const int x = cx + dx;
            if (x < 1 || x >= kWidth - 1) continue;
            if (static_cast<float>(dx * dx + dy * dy) <= r2) {
                const int idx = y * kWidth + x;
                m_material[idx] = static_cast<uint8_t>(mat);
                if (mat == CellMaterial::Wall) {
                    m_pPrev[idx] = 0.0f;
                    m_pCurr[idx] = 0.0f;
                    m_pNext[idx] = 0.0f;
                    m_intensity[idx] = 0.0f;
                }
            }
        }
    }
    rebuildPhysicsArraysLocked();
}

void WaveEngine::paintLine(float x0, float y0, float x1, float y1, float radius, CellMaterial mat) {
    const float dist = std::hypot(x1 - x0, y1 - y0);
    const int steps = std::max(1, static_cast<int>(std::ceil(dist * 1.5f)));
    std::lock_guard<std::mutex> lock(m_mutex);
    const int r = std::max(1, static_cast<int>(std::ceil(radius)));
    const float r2 = radius * radius;

    for (int s = 0; s <= steps; ++s) {
        const float t = static_cast<float>(s) / static_cast<float>(steps);
        const int cx = static_cast<int>(std::round(x0 + (x1 - x0) * t));
        const int cy = static_cast<int>(std::round(y0 + (y1 - y0) * t));
        for (int dy = -r; dy <= r; ++dy) {
            const int y = cy + dy;
            if (y < 1 || y >= kHeight - 1) continue;
            for (int dx = -r; dx <= r; ++dx) {
                const int x = cx + dx;
                if (x < 1 || x >= kWidth - 1) continue;
                if (static_cast<float>(dx * dx + dy * dy) <= r2) {
                    const int idx = y * kWidth + x;
                    m_material[idx] = static_cast<uint8_t>(mat);
                    if (mat == CellMaterial::Wall) {
                        m_pPrev[idx] = 0.0f;
                        m_pCurr[idx] = 0.0f;
                        m_pNext[idx] = 0.0f;
                        m_intensity[idx] = 0.0f;
                    }
                }
            }
        }
    }
    rebuildPhysicsArraysLocked();
}

void WaveEngine::dropImpulse(float gx, float gy, float strength) {
    std::lock_guard<std::mutex> lock(m_mutex);
    const int cx = static_cast<int>(std::round(clampf(gx, 2.0f, kWidth - 3.0f)));
    const int cy = static_cast<int>(std::round(clampf(gy, 2.0f, kHeight - 3.0f)));
    for (int dy = -2; dy <= 2; ++dy) {
        for (int dx = -2; dx <= 2; ++dx) {
            const int x = cx + dx;
            const int y = cy + dy;
            if (x < 1 || x >= kWidth - 1 || y < 1 || y >= kHeight - 1) continue;
            const int idx = y * kWidth + x;
            if (m_material[idx] == static_cast<uint8_t>(CellMaterial::Wall)) continue;
            const float w = std::exp(-0.55f * static_cast<float>(dx * dx + dy * dy));
            m_pCurr[idx] += strength * w;
        }
    }
}

void WaveEngine::setEmitterPos(float gx, float gy) {
    std::lock_guard<std::mutex> lock(m_mutex);
    m_targetEx = clampf(gx, 4.0f, kWidth - 5.0f);
    m_targetEy = clampf(gy, 4.0f, kHeight - 5.0f);
}

void WaveEngine::setHydrophonePos(float gx, float gy) {
    std::lock_guard<std::mutex> lock(m_mutex);
    m_targetHx = clampf(gx, 6.0f, kWidth - 7.0f);
    m_targetHy = clampf(gy, 6.0f, kHeight - 7.0f);
}

void WaveEngine::setHydrophoneAngle(float radians) {
    std::lock_guard<std::mutex> lock(m_mutex);
    m_targetHAngle = radians;
}

void WaveEngine::getTransducers(float& ex, float& ey, float& hx, float& hy, float& hAngle) const {
    std::lock_guard<std::mutex> lock(m_mutex);
    ex = m_currEx;
    ey = m_currEy;
    hx = m_currHx;
    hy = m_currHy;
    hAngle = m_currHAngle;
}

void WaveEngine::loadPreset(PresetId preset) {
    std::lock_guard<std::mutex> lock(m_mutex);
    std::fill(m_material.begin(), m_material.end(), static_cast<uint8_t>(CellMaterial::Medium));
    std::fill(m_pPrev.begin(), m_pPrev.end(), 0.0f);
    std::fill(m_pCurr.begin(), m_pCurr.end(), 0.0f);
    std::fill(m_pNext.begin(), m_pNext.end(), 0.0f);
    std::fill(m_intensity.begin(), m_intensity.end(), 0.0f);
    m_undoStack.clear();
    m_redoStack.clear();
    m_orbitEnabled.store(false, std::memory_order_relaxed);
    m_absorbingEdges.store(true, std::memory_order_relaxed);

    auto setCell = [&](int x, int y, CellMaterial m) {
        if (x >= 1 && x < kWidth - 1 && y >= 1 && y < kHeight - 1) {
            m_material[y * kWidth + x] = static_cast<uint8_t>(m);
        }
    };

    switch (preset) {
    case PresetId::DoubleSlit: {
        // Classic precision double-slit diffraction wall
        const int wx = 68;
        const int mid = kHeight / 2;
        for (int y = 2; y < kHeight - 2; ++y) {
            const bool slit1 = (y >= mid - 18 && y <= mid - 11);
            const bool slit2 = (y >= mid + 11 && y <= mid + 18);
            if (!slit1 && !slit2) {
                setCell(wx, y, CellMaterial::Wall);
                setCell(wx + 1, y, CellMaterial::Wall);
            }
        }
        m_targetEx = m_currEx = 30.0f;
        m_targetEy = m_currEy = static_cast<float>(mid);
        m_targetHx = m_currHx = 122.0f;
        m_targetHy = m_currHy = static_cast<float>(mid);
        m_targetHAngle = m_currHAngle = 0.0f;
        m_emitterMode.store(static_cast<int>(EmitterMode::Tone), std::memory_order_relaxed);
        m_frequency.store(560.0f, std::memory_order_relaxed);
        break;
    }
    case PresetId::ParabolicDish: {
        // Parabolic reflector focusing plane/point waves onto a sharp focal point
        const float vx = 24.0f;
        const float vy = static_cast<float>(kHeight / 2);
        const float focal = 26.0f;
        for (int y = 14; y <= kHeight - 14; ++y) {
            const float dy = static_cast<float>(y) - vy;
            const float x = vx + (dy * dy) / (4.0f * focal);
            const int ix = static_cast<int>(std::round(x));
            for (int t = 0; t < 3; ++t) {
                setCell(ix - t, y, CellMaterial::Wall);
            }
        }
        m_targetEx = m_currEx = 126.0f;
        m_targetEy = m_currEy = vy;
        m_targetHx = m_currHx = vx + focal;
        m_targetHy = m_currHy = vy;
        m_targetHAngle = m_currHAngle = 0.0f;
        m_emitterMode.store(static_cast<int>(EmitterMode::Pulse), std::memory_order_relaxed);
        m_frequency.store(640.0f, std::memory_order_relaxed);
        break;
    }
    case PresetId::WhisperingGallery: {
        // Elliptical acoustic gallery: waves from Focus 1 converge cleanly at Focus 2!
        const float cx = 80.0f, cy = static_cast<float>(kHeight / 2);
        const float a = 62.0f, b = 44.0f;
        const float c = std::sqrt(a * a - b * b); // focal offset ≈ 43.7
        for (int y = 2; y < kHeight - 2; ++y) {
            for (int x = 2; x < kWidth - 2; ++x) {
                const float nx = (x - cx) / a;
                const float ny = (y - cy) / b;
                const float r = nx * nx + ny * ny;
                if (r >= 0.94f && r <= 1.07f) {
                    setCell(x, y, CellMaterial::Wall);
                }
            }
        }
        m_targetEx = m_currEx = cx - c;
        m_targetEy = m_currEy = cy;
        m_targetHx = m_currHx = cx + c;
        m_targetHy = m_currHy = cy;
        m_targetHAngle = m_currHAngle = 0.0f;
        m_emitterMode.store(static_cast<int>(EmitterMode::Pulse), std::memory_order_relaxed);
        m_frequency.store(620.0f, std::memory_order_relaxed);
        break;
    }
    case PresetId::AcousticLens: {
        // Biconvex slow-medium refractive acoustic lens (Snell's law convergence)
        const float cx = 76.0f, cy = static_cast<float>(kHeight / 2);
        const float R = 50.0f;
        const float sep = 35.0f;
        for (int y = 14; y <= kHeight - 14; ++y) {
            for (int x = 56; x <= 96; ++x) {
                const float d1 = std::hypot(x - (cx - sep), y - cy);
                const float d2 = std::hypot(x - (cx + sep), y - cy);
                if (d1 < R && d2 < R) {
                    setCell(x, y, CellMaterial::Lens);
                }
            }
        }
        m_targetEx = m_currEx = 26.0f;
        m_targetEy = m_currEy = cy;
        m_targetHx = m_currHx = 128.0f;
        m_targetHy = m_currHy = cy;
        m_targetHAngle = m_currHAngle = 0.0f;
        m_emitterMode.store(static_cast<int>(EmitterMode::Tone), std::memory_order_relaxed);
        m_frequency.store(580.0f, std::memory_order_relaxed);
        break;
    }
    case PresetId::DopplerOrbit: {
        const float cy = static_cast<float>(kHeight / 2);
        m_targetEx = m_currEx = 52.0f;
        m_targetEy = m_currEy = cy;
        m_targetHx = m_currHx = 114.0f;
        m_targetHy = m_currHy = cy;
        m_targetHAngle = m_currHAngle = 0.0f;
        m_orbitEnabled.store(true, std::memory_order_relaxed);
        m_emitterMode.store(static_cast<int>(EmitterMode::Tone), std::memory_order_relaxed);
        m_frequency.store(520.0f, std::memory_order_relaxed);
        break;
    }
    case PresetId::HelmholtzCavity: {
        const int cy = kHeight / 2;
        const int x0 = 88, x1 = 136, y0 = cy - 26, y1 = cy + 26;
        for (int x = x0; x <= x1; ++x) {
            setCell(x, y0, CellMaterial::Wall);
            setCell(x, y0 + 1, CellMaterial::Wall);
            setCell(x, y1, CellMaterial::Wall);
            setCell(x, y1 - 1, CellMaterial::Wall);
        }
        for (int y = y0; y <= y1; ++y) {
            setCell(x1, y, CellMaterial::Wall);
            setCell(x1 - 1, y, CellMaterial::Wall);
            if (y < cy - 5 || y > cy + 5) {
                setCell(x0, y, CellMaterial::Wall);
                setCell(x0 + 1, y, CellMaterial::Wall);
            }
        }
        for (int x = x0 - 12; x <= x0; ++x) {
            setCell(x, cy - 6, CellMaterial::Wall);
            setCell(x, cy - 5, CellMaterial::Wall);
            setCell(x, cy + 5, CellMaterial::Wall);
            setCell(x, cy + 6, CellMaterial::Wall);
        }
        m_targetEx = m_currEx = 34.0f;
        m_targetEy = m_currEy = static_cast<float>(cy);
        m_targetHx = m_currHx = 112.0f;
        m_targetHy = m_currHy = static_cast<float>(cy);
        m_targetHAngle = m_currHAngle = 0.0f;
        m_emitterMode.store(static_cast<int>(EmitterMode::Sweep), std::memory_order_relaxed);
        m_frequency.store(480.0f, std::memory_order_relaxed);
        break;
    }
    case PresetId::OpenTank: {
        const float cy = static_cast<float>(kHeight / 2);
        m_targetEx = m_currEx = 44.0f;
        m_targetEy = m_currEy = cy;
        m_targetHx = m_currHx = 116.0f;
        m_targetHy = m_currHy = cy;
        m_targetHAngle = m_currHAngle = 0.0f;
        m_emitterMode.store(static_cast<int>(EmitterMode::Pluck), std::memory_order_relaxed);
        break;
    }
    }

    rebuildPhysicsArraysLocked();
}

float WaveEngine::sampleBilinearLocked(const std::vector<float>& grid, float gx, float gy) const {
    gx = clampf(gx, 1.0f, static_cast<float>(kWidth - 2));
    gy = clampf(gy, 1.0f, static_cast<float>(kHeight - 2));
    const int x0 = static_cast<int>(gx);
    const int y0 = static_cast<int>(gy);
    const float fx = gx - static_cast<float>(x0);
    const float fy = gy - static_cast<float>(y0);
    const int row0 = y0 * kWidth;
    const int row1 = (y0 + 1) * kWidth;
    const float v00 = grid[row0 + x0];
    const float v10 = grid[row0 + x0 + 1];
    const float v01 = grid[row1 + x0];
    const float v11 = grid[row1 + x0 + 1];
    const float top = v00 + (v10 - v00) * fx;
    const float bot = v01 + (v11 - v01) * fx;
    return top + (bot - top) * fy;
}

float WaveEngine::samplePressureAt(float gx, float gy) const {
    std::lock_guard<std::mutex> lock(m_mutex);
    return sampleBilinearLocked(m_pCurr, gx, gy);
}

void WaveEngine::stepPhysicsLocked(float injectSignal) {
    // Smoothly track emitter & hydrophone coordinates (creates authentic Doppler when dragging!)
    if (m_orbitEnabled.load(std::memory_order_relaxed)) {
        m_orbitPhase += 1.45 / static_cast<double>(kSimRate);
        if (m_orbitPhase > kTwoPi) m_orbitPhase -= kTwoPi;
        // Speed ~ 0.16 * wave speed => clear, musical ~16% Doppler pitch shift!
        m_targetEx = 62.0f + 26.0f * static_cast<float>(std::cos(m_orbitPhase));
        m_targetEy = 52.0f + 24.0f * static_cast<float>(std::sin(m_orbitPhase));
    }

    const float smooth = 0.0025f;
    m_currEx += (m_targetEx - m_currEx) * smooth;
    m_currEy += (m_targetEy - m_currEy) * smooth;
    m_currHx += (m_targetHx - m_currHx) * 0.01f;
    m_currHy += (m_targetHy - m_currHy) * 0.01f;
    m_currHAngle += (m_targetHAngle - m_currHAngle) * 0.01f;

    // Bilinearly inject acoustic excitation at floating-point emitter position
    if (std::abs(injectSignal) > 1e-7f) {
        const float ex = clampf(m_currEx, 2.0f, static_cast<float>(kWidth - 3));
        const float ey = clampf(m_currEy, 2.0f, static_cast<float>(kHeight - 3));
        const int x0 = static_cast<int>(ex);
        const int y0 = static_cast<int>(ey);
        const float fx = ex - static_cast<float>(x0);
        const float fy = ey - static_cast<float>(y0);
        const float w[4] = {(1.0f - fx) * (1.0f - fy), fx * (1.0f - fy), (1.0f - fx) * fy, fx * fy};
        const int idx[4] = {y0 * kWidth + x0, y0 * kWidth + x0 + 1, (y0 + 1) * kWidth + x0, (y0 + 1) * kWidth + x0 + 1};
        for (int i = 0; i < 4; ++i) {
            if (m_material[idx[i]] != static_cast<uint8_t>(CellMaterial::Wall)) {
                m_pCurr[idx[i]] += injectSignal * w[i];
            }
        }
    }

    // Core 2D FDTD acoustic wave equation update (auto-vectorizes cleanly with AVX2 under -O3)
    const float* __restrict pCurr = m_pCurr.data();
    const float* __restrict pPrev = m_pPrev.data();
    const float* __restrict c2Arr = m_c2.data();
    const float* __restrict dampArr = m_damp.data();
    float* __restrict pNext = m_pNext.data();
    float* __restrict inten = m_intensity.data();

    for (int y = 1; y < kHeight - 1; ++y) {
        const int row = y * kWidth;
        const float* __restrict pc = pCurr + row;
        const float* __restrict pp = pPrev + row;
        const float* __restrict pcUp = pc - kWidth;
        const float* __restrict pcDn = pc + kWidth;
        const float* __restrict k = c2Arr + row;
        const float* __restrict dm = dampArr + row;
        float* __restrict pn = pNext + row;
        float* __restrict in = inten + row;

        for (int x = 1; x < kWidth - 1; ++x) {
            const float lap = pc[x - 1] + pc[x + 1] + pcUp[x] + pcDn[x] - 4.0f * pc[x];
            float v = (2.0f * pc[x] - pp[x] + k[x] * lap) * dm[x];
            // Soft safety clamp keeps the solver unconditionally stable
            if (v > 4.0f) v = 4.0f;
            else if (v < -4.0f) v = -4.0f;
            pn[x] = v;
            in[x] = in[x] * 0.9985f + (v * v) * 0.0015f;
        }
    }

    m_pPrev.swap(m_pCurr);
    m_pCurr.swap(m_pNext);
}

void WaveEngine::stepOnce(float injectSignal) {
    std::lock_guard<std::mutex> lock(m_mutex);
    stepPhysicsLocked(injectSignal);
}

void WaveEngine::renderAudioBlock(float* outStereo, int numFrames, const float* liveInputMono) {
    if (m_paused.load(std::memory_order_relaxed)) {
        std::memset(outStereo, 0, sizeof(float) * static_cast<size_t>(numFrames) * 2);
        return;
    }

    std::lock_guard<std::mutex> lock(m_mutex);

    const auto mode = static_cast<EmitterMode>(m_emitterMode.load(std::memory_order_relaxed));
    const float baseHz = m_frequency.load(std::memory_order_relaxed);
    const float gain = m_gain.load(std::memory_order_relaxed);
    const double invRate = 1.0 / static_cast<double>(kSimRate);

    // 12 kHz solver -> 4x linear upsample to 48 kHz output
    const int simSteps = numFrames / 4;
    float sumSqL = 0.0f;
    float sumSqR = 0.0f;

    for (int s = 0; s < simSteps; ++s) {
        float drive = 0.0f;
        switch (mode) {
        case EmitterMode::Tone: {
            m_phase += static_cast<double>(kTwoPi * baseHz) * invRate;
            if (m_phase > kTwoPi) m_phase -= kTwoPi;
            drive = 0.65f * static_cast<float>(std::sin(m_phase));
            break;
        }
        case EmitterMode::Chord: {
            m_phase += static_cast<double>(kTwoPi * baseHz) * invRate;
            if (m_phase > kTwoPi * 4.0) m_phase -= kTwoPi * 4.0;
            drive = 0.36f * (static_cast<float>(std::sin(m_phase))
                           + 0.65f * static_cast<float>(std::sin(m_phase * 1.5))
                           + 0.40f * static_cast<float>(std::sin(m_phase * 2.0)));
            break;
        }
        case EmitterMode::Pulse: {
            // Crisp Gaussian-windowed acoustic pulse every 0.30s (3600 steps @ 12kHz)
            constexpr int kPeriod = 3600;
            if (m_pulseCounter < 160) {
                const float env = std::sin(kPi * static_cast<float>(m_pulseCounter) / 160.0f);
                m_phase += static_cast<double>(kTwoPi * baseHz) * invRate;
                drive = 1.85f * env * env * static_cast<float>(std::sin(m_phase));
            }
            m_pulseCounter = (m_pulseCounter + 1) % kPeriod;
            break;
        }
        case EmitterMode::Sweep: {
            m_sweepPhase += 0.22 * invRate;
            if (m_sweepPhase >= 1.0) m_sweepPhase -= 1.0;
            const float tri = m_sweepPhase < 0.5 ? static_cast<float>(m_sweepPhase * 2.0)
                                                 : static_cast<float>((1.0 - m_sweepPhase) * 2.0);
            const float sweepHz = 180.0f + tri * 820.0f;
            m_phase += static_cast<double>(kTwoPi * sweepHz) * invRate;
            if (m_phase > kTwoPi) m_phase -= kTwoPi;
            drive = 0.60f * static_cast<float>(std::sin(m_phase));
            break;
        }
        case EmitterMode::Pluck: {
            drive = 0.0f;
            break;
        }
        case EmitterMode::LiveInput: {
            if (liveInputMono) {
                const float inSample = 0.25f * (liveInputMono[s * 4] + liveInputMono[s * 4 + 1]
                                              + liveInputMono[s * 4 + 2] + liveInputMono[s * 4 + 3]);
                drive = clampf(inSample * 2.6f, -1.8f, 1.8f);
            }
            break;
        }
        }

        stepPhysicsLocked(drive);

        // Sample binaural stereo hydrophone capsules (facing angle=0 -> +X: Left ear is UP -Y, Right ear is DOWN +Y)
        const float dx = std::sin(m_currHAngle) * (kEarSpacing * 0.5f);
        const float dy = -std::cos(m_currHAngle) * (kEarSpacing * 0.5f);
        const float rawL = sampleBilinearLocked(m_pCurr, m_currHx + dx, m_currHy + dy);
        const float rawR = sampleBilinearLocked(m_pCurr, m_currHx - dx, m_currHy - dy);

        const float outL = softClip(rawL * 3.4f) * gain;
        const float outR = softClip(rawR * 3.4f) * gain;

        // 4x linear upsample to 48kHz stereo
        const int f0 = s * 4;
        for (int u = 0; u < 4; ++u) {
            const float t = static_cast<float>(u + 1) * 0.25f;
            outStereo[(f0 + u) * 2 + 0] = m_prevOutL + (outL - m_prevOutL) * t;
            outStereo[(f0 + u) * 2 + 1] = m_prevOutR + (outR - m_prevOutR) * t;
        }

        m_prevOutL = outL;
        m_prevOutR = outR;

        sumSqL += outL * outL;
        sumSqR += outR * outR;

        // Decimate into 256-sample oscilloscope ring buffer (every 2nd sim step => 6kHz scope)
        if (++m_scopeDecim >= 2) {
            m_scopeDecim = 0;
            m_scopeL[m_scopePos] = outL;
            m_scopeR[m_scopePos] = outR;
            m_scopePos = (m_scopePos + 1) & 255;
        }
    }

    if (simSteps > 0) {
        const float blockRmsL = std::sqrt(sumSqL / static_cast<float>(simSteps));
        const float blockRmsR = std::sqrt(sumSqR / static_cast<float>(simSteps));
        m_rmsL = m_rmsL * 0.72f + blockRmsL * 0.28f;
        m_rmsR = m_rmsR * 0.72f + blockRmsR * 0.28f;
    }
}

void WaveEngine::copySnapshot(VisualSnapshot& out) const {
    std::lock_guard<std::mutex> lock(m_mutex);
    out.width = kWidth;
    out.height = kHeight;
    out.pressure = m_pCurr;
    out.intensity = m_intensity;
    out.material = m_material;
    out.emitterX = m_currEx;
    out.emitterY = m_currEy;
    out.hydroX = m_currHx;
    out.hydroY = m_currHy;
    out.hydroAngle = m_currHAngle;
    out.rmsL = m_rmsL;
    out.rmsR = m_rmsR;

    // Unroll scope ring buffer chronologically
    for (int i = 0; i < 256; ++i) {
        const int idx = (m_scopePos + i) & 255;
        out.scopeL[i] = m_scopeL[idx];
        out.scopeR[i] = m_scopeR[idx];
    }
}

std::string WaveEngine::exportChamberJson() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    // Run-length encode material grid into a compact ASCII string ("M", "W", "L", "F")
    std::ostringstream rle;
    auto code = [](uint8_t m) -> char {
        switch (static_cast<CellMaterial>(m)) {
        case CellMaterial::Wall: return 'W';
        case CellMaterial::Lens: return 'L';
        case CellMaterial::Foam: return 'F';
        default: return 'M';
        }
    };

    int runLen = 0;
    char runChar = code(m_material[0]);
    for (int i = 0; i < kCells; ++i) {
        char c = code(m_material[i]);
        if (c == runChar) {
            ++runLen;
        } else {
            rle << runLen << runChar;
            runChar = c;
            runLen = 1;
        }
    }
    if (runLen > 0) rle << runLen << runChar;

    std::ostringstream out;
    out << "{\n"
        << "  \"format\": \"sonotank-chamber-v1\",\n"
        << "  \"width\": " << kWidth << ",\n"
        << "  \"height\": " << kHeight << ",\n"
        << "  \"emitterX\": " << m_targetEx << ",\n"
        << "  \"emitterY\": " << m_targetEy << ",\n"
        << "  \"hydroX\": " << m_targetHx << ",\n"
        << "  \"hydroY\": " << m_targetHy << ",\n"
        << "  \"hydroAngle\": " << m_targetHAngle << ",\n"
        << "  \"frequency\": " << m_frequency.load(std::memory_order_relaxed) << ",\n"
        << "  \"absorbingEdges\": " << (m_absorbingEdges.load(std::memory_order_relaxed) ? "true" : "false") << ",\n"
        << "  \"rle\": \"" << rle.str() << "\"\n"
        << "}\n";
    return out.str();
}

bool WaveEngine::importChamberJson(const std::string& jsonText, std::string* errOut) {
    auto extractNumber = [&](const std::string& key, float& val) -> bool {
        const std::string pat = "\"" + key + "\":";
        auto pos = jsonText.find(pat);
        if (pos == std::string::npos) return false;
        pos += pat.size();
        while (pos < jsonText.size() && (jsonText[pos] == ' ' || jsonText[pos] == '\t')) ++pos;
        char* endPtr = nullptr;
        val = std::strtof(jsonText.c_str() + pos, &endPtr);
        return endPtr != (jsonText.c_str() + pos);
    };

    if (jsonText.find("sonotank-chamber-v1") == std::string::npos) {
        if (errOut) *errOut = "Unsupported chamber format";
        return false;
    }

    auto rleKey = jsonText.find("\"rle\":");
    if (rleKey == std::string::npos) {
        if (errOut) *errOut = "Missing geometry RLE data";
        return false;
    }
    auto q1 = jsonText.find('"', rleKey + 6);
    auto q2 = (q1 != std::string::npos) ? jsonText.find('"', q1 + 1) : std::string::npos;
    if (q1 == std::string::npos || q2 == std::string::npos) {
        if (errOut) *errOut = "Malformed geometry RLE string";
        return false;
    }
    const std::string rle = jsonText.substr(q1 + 1, q2 - q1 - 1);

    std::vector<uint8_t> decoded;
    decoded.reserve(kCells);
    size_t i = 0;
    while (i < rle.size()) {
        int count = 0;
        while (i < rle.size() && rle[i] >= '0' && rle[i] <= '9') {
            count = count * 10 + (rle[i] - '0');
            if (count > kCells) {
                if (errOut) *errOut = "RLE run exceeds tank capacity";
                return false;
            }
            ++i;
        }
        if (i >= rle.size() || count <= 0) {
            if (errOut) *errOut = "Invalid RLE token";
            return false;
        }
        uint8_t mat = static_cast<uint8_t>(CellMaterial::Medium);
        switch (rle[i++]) {
        case 'M': mat = static_cast<uint8_t>(CellMaterial::Medium); break;
        case 'W': mat = static_cast<uint8_t>(CellMaterial::Wall); break;
        case 'L': mat = static_cast<uint8_t>(CellMaterial::Lens); break;
        case 'F': mat = static_cast<uint8_t>(CellMaterial::Foam); break;
        default:
            if (errOut) *errOut = "Unknown material code in RLE";
            return false;
        }
        if (static_cast<int>(decoded.size()) + count > kCells) {
            if (errOut) *errOut = "Decoded geometry exceeds tank size";
            return false;
        }
        decoded.insert(decoded.end(), static_cast<size_t>(count), mat);
    }

    if (static_cast<int>(decoded.size()) != kCells) {
        if (errOut) *errOut = "Decoded geometry size mismatch";
        return false;
    }

    pushUndoState();
    std::lock_guard<std::mutex> lock(m_mutex);
    m_material = std::move(decoded);
    float v = 0.0f;
    if (extractNumber("emitterX", v)) m_targetEx = m_currEx = clampf(v, 4.0f, kWidth - 5.0f);
    if (extractNumber("emitterY", v)) m_targetEy = m_currEy = clampf(v, 4.0f, kHeight - 5.0f);
    if (extractNumber("hydroX", v))   m_targetHx = m_currHx = clampf(v, 6.0f, kWidth - 7.0f);
    if (extractNumber("hydroY", v))   m_targetHy = m_currHy = clampf(v, 6.0f, kHeight - 7.0f);
    if (extractNumber("hydroAngle", v)) m_targetHAngle = m_currHAngle = v;
    if (extractNumber("frequency", v)) m_frequency.store(clampf(v, 60.0f, 1800.0f), std::memory_order_relaxed);
    if (jsonText.find("\"absorbingEdges\": false") != std::string::npos) {
        m_absorbingEdges.store(false, std::memory_order_relaxed);
    } else if (jsonText.find("\"absorbingEdges\": true") != std::string::npos) {
        m_absorbingEdges.store(true, std::memory_order_relaxed);
    }
    std::fill(m_pPrev.begin(), m_pPrev.end(), 0.0f);
    std::fill(m_pCurr.begin(), m_pCurr.end(), 0.0f);
    std::fill(m_pNext.begin(), m_pNext.end(), 0.0f);
    std::fill(m_intensity.begin(), m_intensity.end(), 0.0f);
    rebuildPhysicsArraysLocked();
    return true;
}

bool WaveEngine::writeStereoWav(const std::string& filePath, const std::vector<float>& interleavedStereo, int sampleRate) {
    if (interleavedStereo.empty() || (interleavedStereo.size() % 2) != 0) return false;
    std::ofstream f(filePath, std::ios::binary | std::ios::trunc);
    if (!f) return false;

    const uint32_t numSamples = static_cast<uint32_t>(interleavedStereo.size());
    const uint32_t dataBytes = numSamples * sizeof(int16_t);
    const uint32_t riffSize = 36 + dataBytes;
    const uint16_t audioFmt = 1; // PCM
    const uint16_t channels = 2;
    const uint32_t rate = static_cast<uint32_t>(sampleRate);
    const uint16_t bitsPerSample = 16;
    const uint16_t blockAlign = channels * (bitsPerSample / 8);
    const uint32_t byteRate = rate * blockAlign;

    f.write("RIFF", 4);
    f.write(reinterpret_cast<const char*>(&riffSize), 4);
    f.write("WAVEfmt ", 8);
    const uint32_t fmtSize = 16;
    f.write(reinterpret_cast<const char*>(&fmtSize), 4);
    f.write(reinterpret_cast<const char*>(&audioFmt), 2);
    f.write(reinterpret_cast<const char*>(&channels), 2);
    f.write(reinterpret_cast<const char*>(&rate), 4);
    f.write(reinterpret_cast<const char*>(&byteRate), 4);
    f.write(reinterpret_cast<const char*>(&blockAlign), 2);
    f.write(reinterpret_cast<const char*>(&bitsPerSample), 2);
    f.write("data", 4);
    f.write(reinterpret_cast<const char*>(&dataBytes), 4);

    std::vector<int16_t> pcm(numSamples);
    for (uint32_t i = 0; i < numSamples; ++i) {
        const float s = clampf(interleavedStereo[i], -1.0f, 1.0f);
        pcm[i] = static_cast<int16_t>(std::lrint(s * 32767.0f));
    }
    f.write(reinterpret_cast<const char*>(pcm.data()), static_cast<std::streamsize>(dataBytes));
    return f.good();
}

bool WaveEngine::exportRoomImpulseWav(const std::string& filePath, float durationSec) const {
    durationSec = clampf(durationSec, 0.1f, 4.0f);
    // Clone geometry & transducer positions under lock, then solve completely off-lock
    std::vector<uint8_t> matCopy;
    std::vector<float> c2Copy, dampCopy;
    float ex, ey, hx, hy, hAngle;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        matCopy = m_material;
        c2Copy = m_c2;
        dampCopy = m_damp;
        ex = m_currEx;
        ey = m_currEy;
        hx = m_currHx;
        hy = m_currHy;
        hAngle = m_currHAngle;
    }

    const int simSteps = static_cast<int>(durationSec * kSimRate);
    std::vector<float> pPrev(kCells, 0.0f), pCurr(kCells, 0.0f), pNext(kCells, 0.0f);
    std::vector<float> stereo(static_cast<size_t>(simSteps) * 8, 0.0f);

    // Inject a clean unit acoustic impulse at emitter
    const int ix = static_cast<int>(std::round(clampf(ex, 2.0f, kWidth - 3.0f)));
    const int iy = static_cast<int>(std::round(clampf(ey, 2.0f, kHeight - 3.0f)));
    for (int dy = -1; dy <= 1; ++dy) {
        for (int dx = -1; dx <= 1; ++dx) {
            const int idx = (iy + dy) * kWidth + (ix + dx);
            if (matCopy[idx] != static_cast<uint8_t>(CellMaterial::Wall)) {
                pCurr[idx] = std::exp(-0.7f * static_cast<float>(dx * dx + dy * dy)) * 2.5f;
            }
        }
    }

    const float dxEar = std::sin(hAngle) * (kEarSpacing * 0.5f);
    const float dyEar = -std::cos(hAngle) * (kEarSpacing * 0.5f);
    float prevL = 0.0f, prevR = 0.0f;
    float peak = 1e-6f;

    auto sampleAt = [&](const std::vector<float>& g, float gx, float gy) -> float {
        gx = clampf(gx, 1.0f, static_cast<float>(kWidth - 2));
        gy = clampf(gy, 1.0f, static_cast<float>(kHeight - 2));
        const int x0 = static_cast<int>(gx);
        const int y0 = static_cast<int>(gy);
        const float fx = gx - static_cast<float>(x0);
        const float fy = gy - static_cast<float>(y0);
        const int r0 = y0 * kWidth, r1 = (y0 + 1) * kWidth;
        const float top = g[r0 + x0] + (g[r0 + x0 + 1] - g[r0 + x0]) * fx;
        const float bot = g[r1 + x0] + (g[r1 + x0 + 1] - g[r1 + x0]) * fx;
        return top + (bot - top) * fy;
    };

    for (int s = 0; s < simSteps; ++s) {
        for (int y = 1; y < kHeight - 1; ++y) {
            const int row = y * kWidth;
            for (int x = 1; x < kWidth - 1; ++x) {
                const float lap = pCurr[row + x - 1] + pCurr[row + x + 1]
                                + pCurr[row - kWidth + x] + pCurr[row + kWidth + x]
                                - 4.0f * pCurr[row + x];
                pNext[row + x] = (2.0f * pCurr[row + x] - pPrev[row + x] + c2Copy[row + x] * lap) * dampCopy[row + x];
            }
        }
        pPrev.swap(pCurr);
        pCurr.swap(pNext);

        const float l = sampleAt(pCurr, hx + dxEar, hy + dyEar);
        const float r = sampleAt(pCurr, hx - dxEar, hy - dyEar);
        peak = std::max(peak, std::max(std::abs(l), std::abs(r)));

        const size_t base = static_cast<size_t>(s) * 8;
        for (int u = 0; u < 4; ++u) {
            const float t = static_cast<float>(u + 1) * 0.25f;
            stereo[base + u * 2 + 0] = prevL + (l - prevL) * t;
            stereo[base + u * 2 + 1] = prevR + (r - prevR) * t;
        }
        prevL = l;
        prevR = r;
    }

    // Peak-normalize to -1 dBFS for clean convolution reverb usability
    const float norm = 0.89f / peak;
    for (float& v : stereo) v *= norm;

    return writeStereoWav(filePath, stereo, kAudioRate);
}

} // namespace sonotank
