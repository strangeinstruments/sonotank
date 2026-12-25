#include "controller.h"
#include "scope_view.h"
#include "tank_canvas.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QStandardPaths>
#include <QtConcurrent/QtConcurrent>

#include <cmath>

namespace sonotank {

namespace {
constexpr float kDegToRad = 3.14159265358979323846f / 180.0f;
constexpr float kRadToDeg = 180.0f / 3.14159265358979323846f;
}

Controller::Controller(bool headlessSilent, QObject* parent)
    : QObject(parent)
    , m_audio(m_engine)
{
    m_engine.loadPreset(PresetId::DoubleSlit);
    m_emitterMode = static_cast<int>(m_engine.emitterMode());
    m_audio.start(headlessSilent);

    connect(&m_frameTimer, &QTimer::timeout, this, &Controller::onFrameTick);
    m_frameTimer.start(25); // Smooth 40 FPS visual refresh (~4x lower GUI CPU)

    m_bannerTimer.setSingleShot(true);
    connect(&m_bannerTimer, &QTimer::timeout, this, [this]() {
        m_statusBanner.clear();
        emit statusBannerChanged();
    });
}

Controller::~Controller() {
    m_frameTimer.stop();
    m_audio.stop();
}

void Controller::registerTankCanvas(TankCanvas* canvas) {
    m_tankCanvas = canvas;
    if (m_tankCanvas) {
        m_engine.copySnapshot(m_snap);
        m_tankCanvas->updateSnapshot(m_snap);
    }
}

void Controller::registerScopeView(ScopeView* scope) {
    m_scopeView = scope;
    if (m_scopeView) {
        m_scopeView->updateScope(m_snap.scopeL, m_snap.scopeR);
    }
}

void Controller::showBanner(const QString& text) {
    m_statusBanner = text;
    emit statusBannerChanged();
    m_bannerTimer.start(4200);
}

QString Controller::outputDir() {
    QString base = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    if (base.isEmpty()) base = QDir::homePath();
    QDir dir(base + "/Sonotank");
    if (!dir.exists()) dir.mkpath(".");
    return dir.absolutePath();
}

CellMaterial Controller::toolToMaterial(int tool) {
    switch (tool) {
    case 1: return CellMaterial::Wall;
    case 2: return CellMaterial::Lens;
    case 3: return CellMaterial::Foam;
    default: return CellMaterial::Medium;
    }
}

void Controller::setPresetIndex(int idx) {
    idx = std::max(0, std::min(6, idx));
    m_presetIndex = idx;
    m_engine.loadPreset(static_cast<PresetId>(idx));
    m_emitterMode = static_cast<int>(m_engine.emitterMode());
    m_audio.setLiveInputRequested(m_emitterMode == static_cast<int>(EmitterMode::LiveInput));
    emit presetIndexChanged();
    emit emitterModeChanged();
    emit frequencyChanged();
    emit orbitEnabledChanged();
    emit absorbingEdgesChanged();
    emit historyChanged();
    onFrameTick();
}

void Controller::setActiveTool(int tool) {
    tool = std::max(0, std::min(4, tool));
    if (m_activeTool == tool) return;
    m_activeTool = tool;
    emit activeToolChanged();
}

void Controller::setEmitterMode(int mode) {
    mode = std::max(0, std::min(5, mode));
    if (m_emitterMode == mode) return;
    m_emitterMode = mode;
    m_engine.setEmitterMode(static_cast<EmitterMode>(mode));
    m_audio.setLiveInputRequested(mode == static_cast<int>(EmitterMode::LiveInput));
    emit emitterModeChanged();
    emit telemetryChanged();
}

void Controller::setVizMode(int mode) {
    mode = ((mode % 3) + 3) % 3;
    if (m_vizMode == mode) return;
    m_vizMode = mode;
    emit vizModeChanged();
}

void Controller::setFrequency(qreal hz) {
    m_engine.setFrequency(static_cast<float>(hz));
    emit frequencyChanged();
}

void Controller::setGain(qreal g) {
    m_engine.setGain(static_cast<float>(g));
    emit gainChanged();
}

void Controller::setBrushRadius(qreal r) {
    r = std::max<qreal>(1.0, std::min<qreal>(10.0, r));
    if (qFuzzyCompare(m_brushRadius, r)) return;
    m_brushRadius = r;
    emit brushRadiusChanged();
}

void Controller::setPaused(bool p) {
    if (m_engine.isPaused() == p) return;
    m_engine.setPaused(p);
    emit pausedChanged();
}

void Controller::setMuted(bool m) {
    if (m_audio.isMuted() == m) return;
    m_audio.setMuted(m);
    emit mutedChanged();
}

void Controller::setOrbitEnabled(bool en) {
    if (m_engine.orbitEnabled() == en) return;
    m_engine.setOrbitEnabled(en);
    emit orbitEnabledChanged();
}

void Controller::setAbsorbingEdges(bool absorb) {
    if (m_engine.absorbingEdges() == absorb) return;
    m_engine.setAbsorbingEdges(absorb);
    emit absorbingEdgesChanged();
}

void Controller::setDarkMode(bool d) {
    if (m_darkMode == d) return;
    m_darkMode = d;
    emit darkModeChanged();
}

QString Controller::recordLabel() const {
    if (!m_audio.isRecording()) return "Record WAV";
    return QString("Stop (%1s)").arg(m_audio.recordedSeconds(), 0, 'f', 1);
}

void Controller::dropImpulse(float gx, float gy) {
    m_engine.dropImpulse(gx, gy, 1.8f);
}

void Controller::pingEmitter() {
    float ex, ey, hx, hy, ha;
    m_engine.getTransducers(ex, ey, hx, hy, ha);
    m_engine.dropImpulse(ex, ey, 2.0f);
}

void Controller::setEmitterPos(float gx, float gy) {
    m_engine.setEmitterPos(gx, gy);
}

void Controller::setHydrophonePos(float gx, float gy) {
    m_engine.setHydrophonePos(gx, gy);
}

void Controller::nudgeHydrophone(float dx, float dy) {
    float ex, ey, hx, hy, ha;
    m_engine.getTransducers(ex, ey, hx, hy, ha);
    m_engine.setHydrophonePos(hx + dx, hy + dy);
}

void Controller::nudgeEmitter(float dx, float dy) {
    if (m_engine.orbitEnabled()) setOrbitEnabled(false);
    float ex, ey, hx, hy, ha;
    m_engine.getTransducers(ex, ey, hx, hy, ha);
    m_engine.setEmitterPos(ex + dx, ey + dy);
}

void Controller::rotateHydrophoneDeg(qreal deltaDeg) {
    float ex, ey, hx, hy, ha;
    m_engine.getTransducers(ex, ey, hx, hy, ha);
    m_engine.setHydrophoneAngle(ha + static_cast<float>(deltaDeg) * kDegToRad);
}

void Controller::beginPaintStroke() {
    m_engine.pushUndoState();
    emit historyChanged();
}

void Controller::paintAt(float gx, float gy, float radius, int tool) {
    m_engine.paintBrush(gx, gy, radius, toolToMaterial(tool));
}

void Controller::paintLine(float x0, float y0, float x1, float y1, float radius, int tool) {
    m_engine.paintLine(x0, y0, x1, y1, radius, toolToMaterial(tool));
}

void Controller::undo() {
    if (m_engine.undo()) {
        emit historyChanged();
        showBanner("Undid chamber edit");
    }
}

void Controller::redo() {
    if (m_engine.redo()) {
        emit historyChanged();
        showBanner("Redid chamber edit");
    }
}

void Controller::clearGeometry() {
    m_engine.clearGeometry();
    emit historyChanged();
    showBanner("Cleared chamber geometry");
}

void Controller::clearWaves() {
    m_engine.clearWaves();
    showBanner("Damped wave field");
}

void Controller::resetPreset() {
    setPresetIndex(m_presetIndex);
    showBanner("Reset preset chamber");
}

void Controller::cycleVizMode() {
    setVizMode((m_vizMode + 1) % 3);
}

void Controller::toggleRecording() {
    if (!m_audio.isRecording()) {
        m_audio.startRecording();
        emit recordingChanged();
        showBanner("Recording binaural hydrophone to WAV...");
    } else {
        const QString stamp = QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss");
        const QString path = outputDir() + "/sonotank_recording_" + stamp + ".wav";
        const bool ok = m_audio.stopRecordingAndSave(path.toStdString());
        emit recordingChanged();
        if (ok) {
            showBanner("Saved WAV: " + path);
        } else {
            showBanner("Recording empty or could not write WAV");
        }
    }
}

void Controller::exportRirWav() {
    const QString stamp = QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss");
    const QString path = outputDir() + "/sonotank_rir_" + stamp + ".wav";
    showBanner("Computing 1.5s stereo Room Impulse Response...");
    auto future = QtConcurrent::run([this, path]() {
        const bool ok = m_engine.exportRoomImpulseWav(path.toStdString(), 1.5f);
        QMetaObject::invokeMethod(this, [this, ok, path]() {
            if (ok) showBanner("Exported Chamber RIR WAV: " + path);
            else showBanner("Failed to export Chamber RIR WAV");
        }, Qt::QueuedConnection);
    });
    Q_UNUSED(future);
}

void Controller::saveChamber() {
    const QString path = outputDir() + "/chamber_latest.sonotank.json";
    QFile f(path);
    if (f.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        const std::string json = m_engine.exportChamberJson();
        f.write(json.data(), static_cast<qint64>(json.size()));
        f.close();
        showBanner("Saved chamber: " + path);
    } else {
        showBanner("Could not write chamber file");
    }
}

void Controller::loadChamber() {
    const QString path = outputDir() + "/chamber_latest.sonotank.json";
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) {
        showBanner("No saved chamber found at " + path);
        return;
    }
    const QByteArray bytes = f.readAll();
    std::string err;
    if (m_engine.importChamberJson(bytes.toStdString(), &err)) {
        emit frequencyChanged();
        emit absorbingEdgesChanged();
        emit historyChanged();
        showBanner("Loaded chamber: " + path);
    } else {
        showBanner("Invalid chamber file: " + QString::fromStdString(err));
    }
}

void Controller::warmupSteps(int steps) {
    std::vector<float> dummy(512 * 2, 0.0f);
    const int blocks = std::max(1, steps / 256);
    for (int i = 0; i < blocks; ++i) {
        m_engine.renderAudioBlock(dummy.data(), 512, nullptr);
    }
    onFrameTick();
}

void Controller::onFrameTick() {
    m_engine.copySnapshot(m_snap);
    m_rmsL = m_snap.rmsL;
    m_rmsR = m_snap.rmsR;

    int deg = static_cast<int>(std::lround(m_snap.hydroAngle * kRadToDeg)) % 360;
    if (deg < 0) deg += 360;
    m_hydroAngleDeg = deg;
    m_hydroCoords = QString("%1, %2 cm")
        .arg(static_cast<int>(std::lround(m_snap.hydroX * 2.0f)))
        .arg(static_cast<int>(std::lround(m_snap.hydroY * 2.0f)));

    if (m_tankCanvas) m_tankCanvas->updateSnapshot(m_snap);
    if (m_scopeView) m_scopeView->updateScope(m_snap.scopeL, m_snap.scopeR);
    emit telemetryChanged();
}

} // namespace sonotank
