#include "wave_engine.h"

#include <QFile>
#include <QTemporaryDir>
#include <QtTest/QtTest>

#include <cmath>
#include <vector>

using namespace sonotank;

class WaveEngineTests : public QObject {
    Q_OBJECT

private slots:
    void testStabilityNoNaNOrBlowup() {
        WaveEngine eng;
        eng.loadPreset(PresetId::HelmholtzCavity);
        eng.setAbsorbingEdges(false); // Worst-case fully reflective cavity
        eng.setGain(1.0f);

        std::vector<float> buf(512 * 2, 0.0f);
        for (int b = 0; b < 60; ++b) {
            eng.renderAudioBlock(buf.data(), 512, nullptr);
            for (float s : buf) {
                QVERIFY(std::isfinite(s));
                QVERIFY(std::abs(s) <= 1.05f);
            }
        }
    }

    void testWavePropagationAndWallBlocking() {
        WaveEngine eng;
        eng.loadPreset(PresetId::OpenTank);
        eng.setEmitterMode(EmitterMode::Pluck);
        eng.clearWaves();

        // Build a complete vertical wall at x=80 splitting the tank
        eng.paintLine(80, 1, 80, WaveEngine::kHeight - 2, 2.0f, CellMaterial::Wall);

        // Drop an impulse on the left side
        eng.dropImpulse(50, 52, 2.0f);
        for (int i = 0; i < 120; ++i) eng.stepOnce(0.0f);

        // Left side should have measurable wave energy, right side should be completely shielded
        float leftEnergy = 0.0f;
        float rightEnergy = 0.0f;
        for (int y = 30; y < 74; ++y) {
            leftEnergy += std::abs(eng.samplePressureAt(60, static_cast<float>(y)));
            rightEnergy += std::abs(eng.samplePressureAt(100, static_cast<float>(y)));
        }
        QVERIFY(leftEnergy > 0.05f);
        QVERIFY(rightEnergy < 1e-5f);
    }

    void testDoubleSlitDiffractionReachesHydrophone() {
        WaveEngine eng;
        eng.loadPreset(PresetId::DoubleSlit);
        std::vector<float> buf(512 * 2, 0.0f);
        float maxOut = 0.0f;
        for (int b = 0; b < 40; ++b) {
            eng.renderAudioBlock(buf.data(), 512, nullptr);
            for (float s : buf) maxOut = std::max(maxOut, std::abs(s));
        }
        QVERIFY2(maxOut > 0.02f, "Diffracted wave through double slit must reach binaural hydrophone");
    }

    void testUndoRedoGeometry() {
        WaveEngine eng;
        eng.loadPreset(PresetId::OpenTank);
        QVERIFY(!eng.canUndo());
        eng.pushUndoState();
        eng.paintBrush(80, 52, 3.0f, CellMaterial::Wall);
        QVERIFY(eng.canUndo());
        QVERIFY(!eng.canRedo());

        VisualSnapshot snap1;
        eng.copySnapshot(snap1);
        QCOMPARE(snap1.material[52 * WaveEngine::kWidth + 80], static_cast<uint8_t>(CellMaterial::Wall));

        QVERIFY(eng.undo());
        QVERIFY(eng.canRedo());
        VisualSnapshot snap2;
        eng.copySnapshot(snap2);
        QCOMPARE(snap2.material[52 * WaveEngine::kWidth + 80], static_cast<uint8_t>(CellMaterial::Medium));

        QVERIFY(eng.redo());
        VisualSnapshot snap3;
        eng.copySnapshot(snap3);
        QCOMPARE(snap3.material[52 * WaveEngine::kWidth + 80], static_cast<uint8_t>(CellMaterial::Wall));
    }

    void testChamberJsonRoundTripAndMalformedRejection() {
        WaveEngine eng;
        eng.loadPreset(PresetId::ParabolicDish);
        eng.setFrequency(515.0f);
        eng.setHydrophoneAngle(0.75f);
        const std::string json = eng.exportChamberJson();

        WaveEngine eng2;
        eng2.loadPreset(PresetId::OpenTank);
        std::string err;
        QVERIFY2(eng2.importChamberJson(json, &err), err.c_str());
        QVERIFY(std::abs(eng2.frequency() - 515.0f) < 0.5f);

        // Malformed inputs must fail safely without crashing
        QVERIFY(!eng2.importChamberJson("", &err));
        QVERIFY(!eng2.importChamberJson("{\"format\":\"wrong\"}", &err));
        QVERIFY(!eng2.importChamberJson("{\"format\":\"sonotank-chamber-v1\",\"rle\":\"999999W\"}", &err));
        QVERIFY(!eng2.importChamberJson("{\"format\":\"sonotank-chamber-v1\",\"rle\":\"10Z\"}", &err));
    }

    void testBinauralEarPolarityFacingRight() {
        WaveEngine eng;
        eng.loadPreset(PresetId::OpenTank);
        eng.setEmitterMode(EmitterMode::Pluck);
        eng.setHydrophonePos(80.0f, 58.0f);
        eng.setHydrophoneAngle(0.0f); // Facing right (+X): Left ear is UP (-Y), Right ear is DOWN (+Y)
        eng.clearWaves();

        // Drop impulse directly ABOVE the hydrophone (smaller Y)
        eng.dropImpulse(80.0f, 44.0f, 2.0f);

        std::vector<float> buf(512 * 2, 0.0f);
        float energyL = 0.0f, energyR = 0.0f;
        // Advance just enough for wavefront to hit the upper (Left) capsule first
        eng.renderAudioBlock(buf.data(), 256, nullptr);
        for (int i = 0; i < 256; ++i) {
            energyL += buf[i * 2 + 0] * buf[i * 2 + 0];
            energyR += buf[i * 2 + 1] * buf[i * 2 + 1];
        }
        QVERIFY2(energyL > energyR, "Impulse above hydrophone facing +X must reach Left ear before Right ear");
    }

    void testRoomImpulseWavExport() {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString wavPath = tmp.filePath("test_rir.wav");

        WaveEngine eng;
        eng.loadPreset(PresetId::WhisperingGallery);
        QVERIFY(eng.exportRoomImpulseWav(wavPath.toStdString(), 0.25f));

        QFile f(wavPath);
        QVERIFY(f.exists());
        QVERIFY(f.open(QIODevice::ReadOnly));
        const QByteArray hdr = f.read(12);
        QCOMPARE(hdr.mid(0, 4), QByteArray("RIFF"));
        QCOMPARE(hdr.mid(8, 4), QByteArray("WAVE"));
        // 0.25s * 48000 * 2ch * 2bytes = 48000 bytes + 44 header
        QVERIFY(f.size() >= 48000);
    }
};

QTEST_MAIN(WaveEngineTests)
#include "wave_engine_tests.moc"
