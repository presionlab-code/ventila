#include "control.h"

#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <cmath>
#include <cstddef>
#include <cstring>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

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

bool Control::manual(const Config &c, const Lectura &l) {
    return (c.modo == "fijo" || c.modo == "curva") && l.completa() && l.rpmMaximo > l.rpmHardMin;
}

int Control::pisoTermico(const Lectura &l) {
    const double f = qBound(0.0, (l.maxima() - 70.0) / 15.0, 1.0);
    return int(std::lround(l.rpmHardMin + f * (l.rpmMaximo - l.rpmHardMin)));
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

// Tells systemd the loop is alive. If it hangs, WatchdogSec kills the service
// and ExecStopPost hands the fan back to the SMC.
static void avisarVivo() {
    const QByteArray ruta = qgetenv("NOTIFY_SOCKET");
    sockaddr_un dir{};
    if (ruta.isEmpty() || size_t(ruta.size()) >= sizeof(dir.sun_path))
        return;
    dir.sun_family = AF_UNIX;
    memcpy(dir.sun_path, ruta.constData(), ruta.size());
    if (dir.sun_path[0] == '@')
        dir.sun_path[0] = 0;
    const int fd = ::socket(AF_UNIX, SOCK_DGRAM | SOCK_CLOEXEC, 0);
    if (fd < 0)
        return;
    ::sendto(fd, "WATCHDOG=1", 10, MSG_NOSIGNAL, reinterpret_cast<sockaddr *>(&dir), offsetof(sockaddr_un, sun_path) + ruta.size());
    ::close(fd);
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
    m_sensores.liberar();
    m_sensores.escribirMinimo(Sensores::rpmMinimoDeFabrica());
}

void Servicio::paso() {
    m_config = Config::leer(m_configPath);
    const Lectura l = m_sensores.leer();
    QString error;
    int meta = 0;
    bool manual = false;
    if (!l.valida) {
        error = "No Apple SMC fan found (applesmc)";
        m_sensores.liberar();
    } else {
        meta = Control::objetivo(m_config, l);
        manual = m_sensores.admiteManual() && Control::manual(m_config, l);
        if (manual)
            meta = qMax(meta, Control::pisoTermico(l));
        meta = Control::suavizar(m_ultimo, meta);
        bool bien = true;
        if (manual)
            manual = bien = m_sensores.escribirManual(meta, &error);
        else
            bien = m_sensores.liberar(&error);
        // The minimum follows too: if the SMC takes the fan back, it starts from here.
        if (meta != l.rpmMinimo && !m_sensores.escribirMinimo(meta, bien ? &error : nullptr))
            bien = false;
        if (!bien)
            error = "Cannot set the fan: " + error;
        m_ultimo = meta;
    }
    publicar(l, meta, manual, error);
    avisarVivo();
}

void Servicio::publicar(const Lectura &l, int objetivo, bool manual, const QString &error) {
    QJsonObject o{
        {"tiempo", QDateTime::currentSecsSinceEpoch()}, {"modo", m_config.modo}, {"manual", manual},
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
