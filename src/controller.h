#pragma once

#include "audio_io.h"
#include "wave_engine.h"

#include <QObject>
#include <QString>
#include <QTimer>

namespace sonotank {

class TankCanvas;
class ScopeView;

class Controller : public QObject {
    Q_OBJECT
    Q_PROPERTY(int presetIndex READ presetIndex WRITE setPresetIndex NOTIFY presetIndexChanged)
    Q_PROPERTY(int activeTool READ activeTool WRITE setActiveTool NOTIFY activeToolChanged)
    Q_PROPERTY(int emitterMode READ emitterMode WRITE setEmitterMode NOTIFY emitterModeChanged)
    Q_PROPERTY(int vizMode READ vizMode WRITE setVizMode NOTIFY vizModeChanged)
    Q_PROPERTY(qreal frequency READ frequency WRITE setFrequency NOTIFY frequencyChanged)
    Q_PROPERTY(qreal gain READ gain WRITE setGain NOTIFY gainChanged)
    Q_PROPERTY(qreal brushRadius READ brushRadius WRITE setBrushRadius NOTIFY brushRadiusChanged)
    Q_PROPERTY(bool paused READ paused WRITE setPaused NOTIFY pausedChanged)
    Q_PROPERTY(bool muted READ muted WRITE setMuted NOTIFY mutedChanged)
    Q_PROPERTY(bool orbitEnabled READ orbitEnabled WRITE setOrbitEnabled NOTIFY orbitEnabledChanged)
    Q_PROPERTY(bool absorbingEdges READ absorbingEdges WRITE setAbsorbingEdges NOTIFY absorbingEdgesChanged)
    Q_PROPERTY(bool darkMode READ darkMode WRITE setDarkMode NOTIFY darkModeChanged)
    Q_PROPERTY(bool recording READ recording NOTIFY recordingChanged)
    Q_PROPERTY(bool canUndo READ canUndo NOTIFY historyChanged)
    Q_PROPERTY(bool canRedo READ canRedo NOTIFY historyChanged)
    Q_PROPERTY(bool audioConnected READ audioConnected NOTIFY telemetryChanged)
    Q_PROPERTY(QString audioStatus READ audioStatus NOTIFY telemetryChanged)
    Q_PROPERTY(QString statusBanner READ statusBanner NOTIFY statusBannerChanged)
    Q_PROPERTY(qreal rmsL READ rmsL NOTIFY telemetryChanged)
    Q_PROPERTY(qreal rmsR READ rmsR NOTIFY telemetryChanged)
    Q_PROPERTY(int hydroAngleDeg READ hydroAngleDeg NOTIFY telemetryChanged)
    Q_PROPERTY(QString hydroCoords READ hydroCoords NOTIFY telemetryChanged)
    Q_PROPERTY(QString recordLabel READ recordLabel NOTIFY telemetryChanged)

public:
    explicit Controller(bool headlessSilent = false, QObject* parent = nullptr);
    ~Controller() override;

    void registerTankCanvas(TankCanvas* canvas);
    void registerScopeView(ScopeView* scope);

    int presetIndex() const { return m_presetIndex; }
    void setPresetIndex(int idx);

    int activeTool() const { return m_activeTool; }
    void setActiveTool(int tool);

    int emitterMode() const { return m_emitterMode; }
    void setEmitterMode(int mode);

    int vizMode() const { return m_vizMode; }
    void setVizMode(int mode);

    qreal frequency() const { return m_engine.frequency(); }
    void setFrequency(qreal hz);

    qreal gain() const { return m_engine.gain(); }
    void setGain(qreal g);

    qreal brushRadius() const { return m_brushRadius; }
    void setBrushRadius(qreal r);

    bool paused() const { return m_engine.isPaused(); }
    void setPaused(bool p);

    bool muted() const { return m_audio.isMuted(); }
    void setMuted(bool m);

    bool orbitEnabled() const { return m_engine.orbitEnabled(); }
    void setOrbitEnabled(bool en);

    bool absorbingEdges() const { return m_engine.absorbingEdges(); }
    void setAbsorbingEdges(bool absorb);

    bool darkMode() const { return m_darkMode; }
    void setDarkMode(bool d);

    bool recording() const { return m_audio.isRecording(); }
    bool canUndo() const { return m_engine.canUndo(); }
    bool canRedo() const { return m_engine.canRedo(); }
    bool audioConnected() const { return m_audio.isAudioConnected(); }
    QString audioStatus() const { return QString::fromStdString(m_audio.statusMessage()); }
    QString statusBanner() const { return m_statusBanner; }

    qreal rmsL() const { return m_rmsL; }
    qreal rmsR() const { return m_rmsR; }
    int hydroAngleDeg() const { return m_hydroAngleDeg; }
    QString hydroCoords() const { return m_hydroCoords; }
    QString recordLabel() const;

    // Actions invoked from QML / Canvas
    Q_INVOKABLE void dropImpulse(float gx, float gy);
    Q_INVOKABLE void pingEmitter();
    Q_INVOKABLE void setEmitterPos(float gx, float gy);
    Q_INVOKABLE void setHydrophonePos(float gx, float gy);
    Q_INVOKABLE void nudgeHydrophone(float dx, float dy);
    Q_INVOKABLE void nudgeEmitter(float dx, float dy);
    Q_INVOKABLE void rotateHydrophoneDeg(qreal deltaDeg);
    Q_INVOKABLE void beginPaintStroke();
    Q_INVOKABLE void paintAt(float gx, float gy, float radius, int tool);
    Q_INVOKABLE void paintLine(float x0, float y0, float x1, float y1, float radius, int tool);
    Q_INVOKABLE void undo();
    Q_INVOKABLE void redo();
    Q_INVOKABLE void clearGeometry();
    Q_INVOKABLE void clearWaves();
    Q_INVOKABLE void resetPreset();
    Q_INVOKABLE void cycleVizMode();
    Q_INVOKABLE void toggleRecording();
    Q_INVOKABLE void exportRirWav();
    Q_INVOKABLE void saveChamber();
    Q_INVOKABLE void loadChamber();

    // Used for synchronous warmup in screenshot/test mode
    void warmupSteps(int steps);

signals:
    void presetIndexChanged();
    void activeToolChanged();
    void emitterModeChanged();
    void vizModeChanged();
    void frequencyChanged();
    void gainChanged();
    void brushRadiusChanged();
    void pausedChanged();
    void mutedChanged();
    void orbitEnabledChanged();
    void absorbingEdgesChanged();
    void darkModeChanged();
    void recordingChanged();
    void historyChanged();
    void telemetryChanged();
    void statusBannerChanged();

private slots:
    void onFrameTick();

private:
    void showBanner(const QString& text);
    static CellMaterial toolToMaterial(int tool);
    static QString outputDir();

    WaveEngine m_engine;
    AudioIO m_audio;
    QTimer m_frameTimer;
    QTimer m_bannerTimer;

    TankCanvas* m_tankCanvas = nullptr;
    ScopeView* m_scopeView = nullptr;
    VisualSnapshot m_snap;

    int m_presetIndex = 0;
    int m_activeTool = 0;
    int m_emitterMode = 0;
    int m_vizMode = 0;
    qreal m_brushRadius = 2.6;
    bool m_darkMode = true;

    qreal m_rmsL = 0.0;
    qreal m_rmsR = 0.0;
    int m_hydroAngleDeg = 0;
    QString m_hydroCoords = "122, 52";
    QString m_statusBanner;
};

} // namespace sonotank
