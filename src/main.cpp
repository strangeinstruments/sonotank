#include "controller.h"
#include "scope_view.h"
#include "tank_canvas.h"

#include <QCommandLineParser>
#include <QGuiApplication>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QTimer>

#include <cstdio>

int main(int argc, char* argv[]) {
    QGuiApplication app(argc, argv);
    app.setApplicationName("Sonotank");
    app.setApplicationVersion("0.1.0");
    app.setOrganizationName("Strange Instruments");
    app.setDesktopFileName("sonotank");
    app.setWindowIcon(QIcon(":/sonotank.svg"));

    QQuickStyle::setStyle("Basic");

    QCommandLineParser parser;
    parser.setApplicationDescription("Sonotank — Real-time 2D physical acoustic wave tank & binaural hydrophone");
    parser.addHelpOption();
    parser.addVersionOption();

    QCommandLineOption presetOpt({"p", "preset"}, "Initial preset index (0-6)", "index", "0");
    QCommandLineOption lightOpt("light", "Start in Drafting Vellum light appearance");
    QCommandLineOption vizOpt("viz", "Visualization mode (0=Wave, 1=Energy, 2=Caustic)", "mode", "0");
    QCommandLineOption silentOpt("silent", "Run without opening PipeWire audio hardware");
    QCommandLineOption screenshotOpt("screenshot", "Capture window screenshot to file after warmup and exit", "path");
    QCommandLineOption widthOpt("width", "Initial window width", "px", "1180");
    QCommandLineOption heightOpt("height", "Initial window height", "px", "740");
    parser.addOption(presetOpt);
    parser.addOption(lightOpt);
    parser.addOption(vizOpt);
    parser.addOption(silentOpt);
    parser.addOption(screenshotOpt);
    parser.addOption(widthOpt);
    parser.addOption(heightOpt);
    parser.process(app);

    const bool hasScreenshot = parser.isSet(screenshotOpt);
    const bool silent = parser.isSet(silentOpt) || hasScreenshot;

    qmlRegisterType<sonotank::TankCanvas>("Sonotank", 1, 0, "TankCanvas");
    qmlRegisterType<sonotank::ScopeView>("Sonotank", 1, 0, "ScopeView");

    sonotank::Controller controller(silent);
    controller.setPresetIndex(parser.value(presetOpt).toInt());
    controller.setDarkMode(!parser.isSet(lightOpt));
    controller.setVizMode(parser.value(vizOpt).toInt());

    if (hasScreenshot) {
        // Warm up enough steps for crisp steady-state interference / pulse transit
        controller.warmupSteps(4200);
    }

    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty("ctrl", &controller);
    engine.load(QUrl(QStringLiteral("qrc:/Main.qml")));
    if (engine.rootObjects().isEmpty()) {
        std::fprintf(stderr, "Failed to load Main.qml\n");
        return 1;
    }

    if (hasScreenshot) {
        auto* win = qobject_cast<QQuickWindow*>(engine.rootObjects().first());
        if (win) {
            win->resize(parser.value(widthOpt).toInt(), parser.value(heightOpt).toInt());
        }
        const QString outPath = parser.value(screenshotOpt);
        QTimer::singleShot(180, &app, [win, outPath, &app]() {
            if (win) {
                QImage img = win->grabWindow();
                if (!img.save(outPath)) {
                    std::fprintf(stderr, "Failed to save screenshot to %s\n", qPrintable(outPath));
                }
            }
            app.quit();
        });
    }

    return app.exec();
}
