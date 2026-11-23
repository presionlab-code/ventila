#include "control.h"

#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <cmath>

double Control::temperatura(const Config &c, const Lectura &l) {
    if (c.sensor == "cpu") return l.cpu;
    if (c.sensor == "gpu") return l.gpu();
    if (c.sensor == "memoria") return l.memoria;
    return l.maxima();
}

int Control::objetivo(const Config &c, const Lectura &l) {
    const int piso = l.rpmHardMin, techo = l.rpmMaximo > 0 ? l.rpmMaximo : piso;
    // Safety comes first: a hot machine gets the full fan in every mode.
    if (l.maxima() >= kSeguridad || c.modo == "maximo")
        return techo;
    if (c.modo == "fijo")
        return qBound(piso, c.rpm, techo);
    if (c.modo == "curva") {
        const double t = temperatura(c, l);
        if (t < 0) return techo; // a missing sensor is treated as hot, never as cold
        const double f = qBound(0.0, (t - c.inicio) / double(c.tope - c.inicio), 1.0);
        return int(std::lround(piso + f * (techo - piso)));
    }
    return piso; // auto: give the SMC its own floor back
}

int Control::suavizar(int anterior, int nuevo, int paso) {
    if (anterior <= 0 || nuevo >= anterior)
        return nuevo;
    return qMax(nuevo, anterior - paso);
}

Servicio::Servicio(const QString &configPath, const QString &estadoPath, const QString &hwmonRoot, QObject *parent)
    : QObject(parent), m_configPath(configPath), m_estadoPath(estadoPath), m_sensores(hwmonRoot) {
    m_timer.setInterval(2000);
    connect(&m_timer, &QTimer::timeout, this, &Servicio::paso);
}

void Servicio::iniciar() {
    bool existe = false;
    m_config = Config::leer(m_configPath, &existe);
    // "Start in automatic" only applies at boot; the user can change it afterwards.
    if (!existe || m_config.alArrancar == "auto") {
        if (m_config.alArrancar == "auto") m_config.modo = "auto";
        m_config.guardar(m_configPath);
    }
    paso();
    m_timer.start();
}

void Servicio::detener() {
    m_timer.stop();
    // Leaving the fan to the SMC is the safe state when the service stops.
    m_sensores.escribirMinimo(Sensores::rpmMinimoDeFabrica());
}

void Servicio::paso() {
    m_config = Config::leer(m_configPath);
    const Lectura l = m_sensores.leer();
    QString error;
    int meta = 0;
    if (!l.valida) {
        error = "No Apple SMC fan found (applesmc)";
    } else {
        meta = Control::suavizar(m_ultimo, Control::objetivo(m_config, l));
        if (meta != l.rpmMinimo && !m_sensores.escribirMinimo(meta, &error))
            error = "Cannot set the fan: " + error;
        m_ultimo = meta;
    }
    publicar(l, meta, error);
}

void Servicio::publicar(const Lectura &l, int objetivo, const QString &error) {
    QJsonObject o{
        {"tiempo", QDateTime::currentSecsSinceEpoch()}, {"modo", m_config.modo},
        {"rpm", l.rpm}, {"objetivo", objetivo}, {"rpmMin", l.rpmHardMin}, {"rpmMax", l.rpmMaximo},
        {"cpu", l.cpu}, {"gpu1", l.gpu1}, {"gpu2", l.gpu2}, {"memoria", l.memoria},
        {"seguridad", l.maxima() >= Control::kSeguridad}, {"error", error},
    };
    QDir().mkpath(QFileInfo(m_estadoPath).absolutePath());
    QSaveFile f(m_estadoPath);
    if (f.open(QIODevice::WriteOnly)) {
        f.write(QJsonDocument(o).toJson(QJsonDocument::Compact));
        f.commit();
        QFile::setPermissions(m_estadoPath, QFile::ReadOwner | QFile::WriteOwner | QFile::ReadGroup | QFile::ReadOther);
    }
}
