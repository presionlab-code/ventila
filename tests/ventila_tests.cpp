#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>
#include <QtTest>

#include "backend.h"
#include "config.h"
#include "control.h"
#include "sensores.h"
#include "theme.h"
#include "translator.h"

class VentilaTests : public QObject {
    Q_OBJECT

    static void write(const QString &path, const QByteArray &contents) {
        QDir().mkpath(QFileInfo(path).absolutePath());
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(contents);
    }
    static QByteArray leer(const QString &path) { QFile f(path); f.open(QIODevice::ReadOnly); return f.readAll().trimmed(); }

    // A fake Mac Pro: applesmc with a fan and a few SMC sensors, plus coretemp.
    static void macFalsa(const QString &root, int cpu, int gpu1, int gpu2, int mem) {
        const QString smc = root + "/hwmon2", core = root + "/hwmon1";
        write(smc + "/name", "applesmc\n");
        write(smc + "/fan1_input", "900\n"); write(smc + "/fan1_min", "790\n"); write(smc + "/fan1_max", "2229\n");
        write(smc + "/pwm1_enable", "2\n"); write(smc + "/fan1_target", "2229\n");
        int i = 1;
        auto t = [&](const char *k, int c) { write(smc + QString("/temp%1_label").arg(i), k); write(smc + QString("/temp%1_input").arg(i++), QByteArray::number(c * 1000)); };
        t("TG0D", gpu1); t("TG1D", gpu2); t("TM0P", mem); t("TM1D", -127); t("TC0P", 40);
        write(core + "/name", "coretemp\n");
        write(core + "/temp1_label", "Package id 0\n"); write(core + "/temp1_input", QByteArray::number(cpu * 1000));
    }

private slots:
    void curvaVaDelPisoAlTecho() {
        Config c; c.modo = "curva"; c.sensor = "gpu"; c.inicio = 50; c.tope = 80;
        Lectura l; l.rpmHardMin = 790; l.rpmMaximo = 2229; l.cpu = 40; l.memoria = 45;
        l.gpu1 = 45; QCOMPARE(Control::objetivo(c, l), 790);
        l.gpu1 = 65; QCOMPARE(Control::objetivo(c, l), 1510);   // halfway
        l.gpu1 = 85; QCOMPARE(Control::objetivo(c, l), 2229);
    }

    void seguridadGanaATodoModo() {
        Config c; c.modo = "fijo"; c.rpm = 900;
        Lectura l; l.rpmHardMin = 790; l.rpmMaximo = 2229; l.cpu = 50; l.gpu1 = 50; l.memoria = 89;
        QCOMPARE(Control::objetivo(c, l), 2229);
        c.modo = "auto"; QCOMPARE(Control::objetivo(c, l), 2229);
    }

    void fijoYAutoRespetanLosLimites() {
        Lectura l; l.rpmHardMin = 790; l.rpmMaximo = 2229; l.cpu = 40;
        Config c; c.modo = "fijo"; c.rpm = 100; QCOMPARE(Control::objetivo(c, l), 790);
        c.rpm = 9000; QCOMPARE(Control::objetivo(c, l), 2229);
        c.modo = "auto"; QCOMPARE(Control::objetivo(c, l), 790);
        c.modo = "maximo"; QCOMPARE(Control::objetivo(c, l), 2229);
    }

    void sensorAusenteCuentaComoCaliente() {
        Config c; c.modo = "curva"; c.sensor = "gpu";
        Lectura l; l.rpmHardMin = 790; l.rpmMaximo = 2229; // both GPUs missing (-1)
        QCOMPARE(Control::objetivo(c, l), 2229);
    }

    void suavizadoBajaPocoAPoco() {
        QCOMPARE(Control::suavizar(1000, 2000), 2000);   // up at once
        QCOMPARE(Control::suavizar(2000, 800), 1880);    // down 120 per tick
        QCOMPARE(Control::suavizar(850, 800), 800);
    }

    void configSeGuardaYSeCorrige() {
        QTemporaryDir dir;
        const QString p = dir.filePath("v/config.json");
        Config c; c.modo = "fijo"; c.rpm = 1500; c.sensor = "memoria"; c.inicio = 60; c.tope = 62; c.alArrancar = "auto";
        QVERIFY(c.guardar(p));
        const Config r = Config::leer(p);
        QCOMPARE(r.modo, QString("fijo")); QCOMPARE(r.rpm, 1500); QCOMPARE(r.sensor, QString("memoria"));
        QCOMPARE(r.tope, 65); // at least 5 degrees above the start
        write(p, R"({"modo":"turbo","sensor":"x"})");
        QCOMPARE(Config::leer(p).modo, QString("curva"));
        QCOMPARE(Config::leer(p).sensor, QString("todos"));
    }

    void sensoresLeenLaMac() {
        QTemporaryDir dir; macFalsa(dir.path(), 55, 61, 58, 48);
        const Lectura l = Sensores(dir.path()).leer();
        QVERIFY(l.valida);
        QCOMPARE(l.rpm, 900); QCOMPARE(l.rpmMaximo, 2229);
        QCOMPARE(l.cpu, 55.0); QCOMPARE(l.gpu1, 61.0); QCOMPARE(l.gpu2, 58.0);
        QCOMPARE(l.memoria, 48.0); // the -127 "not connected" sensor is ignored
    }

    void servicioAjustaElVentiladorYPublica() {
        QTemporaryDir dir; macFalsa(dir.path() + "/hw", 50, 80, 60, 50);
        Config c; c.modo = "curva"; c.sensor = "todos"; c.inicio = 50; c.tope = 80;
        QVERIFY(c.guardar(dir.filePath("config.json")));
        Servicio s(dir.filePath("config.json"), dir.filePath("run/estado.json"), dir.path() + "/hw");
        s.iniciar();
        QCOMPARE(leer(dir.path() + "/hw/hwmon2/fan1_min"), QByteArray("2229"));
        const auto o = QJsonDocument::fromJson(leer(dir.filePath("run/estado.json"))).object();
        QCOMPARE(o.value("objetivo").toInt(), 2229);
        QCOMPARE(o.value("gpu1").toDouble(), 80.0);
        s.detener();
        QCOMPARE(leer(dir.path() + "/hw/hwmon2/fan1_min"), QByteArray("790")); // back to the SMC
    }

    // The SMC holds the fan at full speed; Ventila must be able to slow it down.
    void manualBajaElVentiladorYLoDevuelve() {
        QTemporaryDir dir; macFalsa(dir.path() + "/hw", 42, 41, 44, 53);
        const QString smc = dir.path() + "/hw/hwmon2", cfg = dir.filePath("config.json");
        Config c; c.modo = "fijo"; c.rpm = 1200; QVERIFY(c.guardar(cfg));
        Servicio s(cfg, dir.filePath("estado.json"), dir.path() + "/hw");
        s.iniciar();
        QCOMPARE(leer(smc + "/pwm1_enable"), QByteArray("1"));
        QCOMPARE(leer(smc + "/fan1_target"), QByteArray("1200"));
        write(smc + "/pwm1_enable", "2"); // the SMC takes it back, as after a suspend
        s.paso(); QCOMPARE(leer(smc + "/pwm1_enable"), QByteArray("1"));
        c.modo = "auto"; QVERIFY(c.guardar(cfg));
        s.paso(); QCOMPARE(leer(smc + "/pwm1_enable"), QByteArray("2"));
        c.modo = "curva"; QVERIFY(c.guardar(cfg));
        s.paso(); QCOMPARE(leer(smc + "/pwm1_enable"), QByteArray("1"));
        s.detener();
        QCOMPARE(leer(smc + "/pwm1_enable"), QByteArray("2"));
        QCOMPARE(leer(smc + "/fan1_min"), QByteArray("790"));
    }

    void sinUnSensorMandaElSmc() {
        QTemporaryDir dir; macFalsa(dir.path() + "/hw", 42, 41, 44, 53);
        const QString smc = dir.path() + "/hw/hwmon2", cfg = dir.filePath("config.json");
        Config c; c.modo = "fijo"; c.rpm = 1200; QVERIFY(c.guardar(cfg));
        Servicio s(cfg, dir.filePath("estado.json"), dir.path() + "/hw");
        s.iniciar(); QCOMPARE(leer(smc + "/pwm1_enable"), QByteArray("1"));
        write(smc + "/temp3_input", "-127000"); // the memory sensor disappears
        s.paso(); QCOMPARE(leer(smc + "/pwm1_enable"), QByteArray("2"));
        s.detener();
    }

    void manualAceleraConElCalor() {
        Lectura l; l.rpmMaximo = 2600; l.cpu = l.gpu1 = l.gpu2 = 40;
        l.memoria = 60; QCOMPARE(Control::pisoTermico(l), 790);
        l.memoria = 77.5; QCOMPARE(Control::pisoTermico(l), 1695);
        l.memoria = 86; QCOMPARE(Control::pisoTermico(l), 2600);
    }

    void arrancarEnAutomatico() {
        QTemporaryDir dir; macFalsa(dir.path() + "/hw", 50, 50, 50, 50);
        Config c; c.modo = "maximo"; c.alArrancar = "auto";
        QVERIFY(c.guardar(dir.filePath("config.json")));
        Servicio s(dir.filePath("config.json"), dir.filePath("estado.json"), dir.path() + "/hw");
        s.iniciar();
        QCOMPARE(Config::leer(dir.filePath("config.json")).modo, QString("auto"));
        s.detener();
    }

    void ventanaVeSiElServicioNoCorre() {
        QTemporaryDir dir;
        Backend b(dir.filePath("config.json"), dir.filePath("estado.json"));
        QVERIFY(!b.servicio());
        QVERIFY(!b.error().isEmpty());
        b.setRpmFijo(1600);
        QCOMPARE(b.modo(), QString("fijo"));
        QCOMPARE(Config::leer(dir.filePath("config.json")).rpm, 1600);
    }

    void espanolMexicoUsaElEspanol() {
        QTemporaryDir dir;
        write(dir.path() + "/language", "es-MX\n");
        Translator t(dir.path() + "/language", ":/i18n");
        QCOMPARE(t.language(), QString("es-MX"));
    }

    void themeFallsBack() {
        QTemporaryDir dir;
        Theme theme(dir.path());
        QCOMPARE(theme.accent(), QString("#FFD60A"));
    }

    void themeReadsAccent() {
        QTemporaryDir dir;
        write(dir.path() + "/theme/colors.toml", "accent = \"#ee0000\"\n");
        Theme theme(dir.path());
        QCOMPARE(theme.accent(), QString("#ee0000"));
        QCOMPARE(theme.accentForeground(), QString("black")); // WCAG: black reads better on this red
    }
};

QTEST_MAIN(VentilaTests)
#include "ventila_tests.moc"
