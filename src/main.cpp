// ventila — controls the Mac Pro's fan from Omarchy: automatic, fixed, by
// temperature, or full speed, kept at boot by a small system service.

#include <QCoreApplication>
#include <QFile>
#include <QGuiApplication>
#include <QIcon>
#include <QJsonDocument>
#include <QJsonObject>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QSocketNotifier>
#include <QTextStream>
#include <QUrl>
#include <csignal>
#include <sys/socket.h>
#include <unistd.h>

#include "backend.h"
#include "config.h"
#include "control.h"
#include "theme.h"
#include "translator.h"

static int fds[2];
static void alSalir(int) { char c = 1; (void)::write(fds[0], &c, 1); }

// Runs as root from ventila.service. SIGTERM hands the fan back to the SMC.
static int servicio(int argc, char *argv[]) {
    QCoreApplication app(argc, argv);
    Servicio s(Backend::rutaConfig(), Backend::rutaEstado());
    ::socketpair(AF_UNIX, SOCK_STREAM, 0, fds);
    QSocketNotifier notifier(fds[1], QSocketNotifier::Read);
    QObject::connect(&notifier, &QSocketNotifier::activated, &app, [&] { s.detener(); app.quit(); });
    std::signal(SIGTERM, alSalir);
    std::signal(SIGINT, alSalir);
    s.iniciar();
    return app.exec();
}

static int uso(QTextStream &err) {
    err << "Usage: ventila [open]\n"
           "       ventila status [--json]\n"
           "       ventila mode auto|max|curve|fixed <rpm>\n"
           "       ventila daemon   (run by ventila.service)\n"
           "       ventila release  (hands the fan back to the SMC; needs root)\n";
    return 1;
}

// Commands that need no display, so scripts and agents can drive the fan.
static int comando(int argc, char *argv[]) {
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QCoreApplication app(argc, argv);
    QTextStream out(stdout), err(stderr);
    const QStringList a = app.arguments().mid(1);
    if (a.value(0) == "status") {
        QFile f(Backend::rutaEstado());
        if (!f.open(QIODevice::ReadOnly)) { err << "The ventila service is not running\n"; return 1; }
        const QByteArray json = f.readAll();
        if (a.contains("--json")) { out << json << "\n"; return 0; }
        const auto o = QJsonDocument::fromJson(json).object();
        auto t = [&](const char *k) { const double v = o.value(k).toDouble(-1); return v < 0 ? QString("—") : QString::number(v, 'f', 0) + " °C"; };
        out << "Mode: " << o.value("modo").toString() << "\nFan: " << o.value("rpm").toInt() << " rpm (target "
            << o.value("objetivo").toInt() << ")\nCPU: " << t("cpu") << "  GPU 1: " << t("gpu1") << "  GPU 2: " << t("gpu2")
            << "  Memory: " << t("memoria") << "\n";
        if (!o.value("error").toString().isEmpty()) err << o.value("error").toString() << "\n";
        return 0;
    }
    if (a.value(0) == "mode") {
        static const QHash<QString, QString> modos{{"auto", "auto"}, {"max", "maximo"}, {"curve", "curva"}, {"fixed", "fijo"}};
        if (!modos.contains(a.value(1))) return uso(err);
        Config c = Config::leer(Backend::rutaConfig());
        c.modo = modos.value(a.value(1));
        if (c.modo == "fijo") {
            bool ok = false; c.rpm = a.value(2).toInt(&ok);
            if (!ok) return uso(err);
        }
        QString error;
        if (!c.guardar(Backend::rutaConfig(), &error)) { err << "Cannot save: " << error << "\n"; return 1; }
        out << "Mode set: " << a.value(1) << "\n";
        return 0;
    }
    if (a.value(0) == "release") {
        QString error;
        const Sensores s;
        if (!s.liberar(&error) || !s.escribirMinimo(Sensores::rpmMinimoDeFabrica(), &error)) { err << "Cannot release the fan: " << error << "\n"; return 1; }
        return 0;
    }
    return uso(err);
}

int main(int argc, char *argv[]) {
    const QString cmd = argc > 1 ? QString::fromLocal8Bit(argv[1]) : QString("open");
    if (cmd == "daemon") return servicio(argc, argv);
    if (cmd != "open") return comando(argc, argv);

    QGuiApplication app(argc, argv);
    app.setApplicationName("ventila");
    app.setApplicationVersion("0.2.0");
    app.setDesktopFileName("ventila");
    app.setWindowIcon(QIcon::fromTheme("ventila"));
    QQuickStyle::setStyle("Material");

    Translator translator;
    app.installTranslator(&translator);
    Theme theme;
    Backend backend;

    QQmlApplicationEngine engine;
    QObject::connect(&translator, &Translator::changed, &engine, &QQmlEngine::retranslate);
    engine.rootContext()->setContextProperty("translator", &translator);
    engine.rootContext()->setContextProperty("theme", &theme);
    engine.rootContext()->setContextProperty("backend", &backend);
    engine.load(QUrl("qrc:/Main.qml"));
    if (engine.rootObjects().isEmpty())
        return 1;
    return app.exec();
}
