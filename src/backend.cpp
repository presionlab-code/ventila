#include "backend.h"

#include <QDateTime>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>

QString Backend::rutaConfig() { return qEnvironmentVariable("VENTILA_CONFIG", "/var/lib/ventila/config.json"); }
QString Backend::rutaEstado() { return qEnvironmentVariable("VENTILA_ESTADO", "/run/ventila/estado.json"); }

Backend::Backend(const QString &configPath, const QString &estadoPath, QObject *parent)
    : QObject(parent), m_configPath(configPath), m_estadoPath(estadoPath) {
    m_config = Config::leer(m_configPath);
    m_timer.setInterval(1000);
    connect(&m_timer, &QTimer::timeout, this, &Backend::refrescar);
    m_timer.start();
    refrescar();
}

void Backend::refrescar() {
    QFile f(m_estadoPath);
    const auto o = f.open(QIODevice::ReadOnly) ? QJsonDocument::fromJson(f.readAll()).object() : QJsonObject();
    // The service writes every two seconds; older than that means it isn't running.
    const bool vivo = !o.isEmpty() && QDateTime::currentSecsSinceEpoch() - o.value("tiempo").toInteger() <= 8;
    m_servicio = vivo;
    m_rpm = o.value("rpm").toInt(); m_objetivo = o.value("objetivo").toInt();
    m_rpmMin = o.value("rpmMin").toInt(790); m_rpmMax = o.value("rpmMax").toInt(2229);
    m_cpu = o.value("cpu").toDouble(-1); m_gpu1 = o.value("gpu1").toDouble(-1);
    m_gpu2 = o.value("gpu2").toDouble(-1); m_memoria = o.value("memoria").toDouble(-1);
    m_seguridad = o.value("seguridad").toBool();
    m_error = vivo ? o.value("error").toString() : tr("The ventila service is not running. Start it with: sudo systemctl enable --now ventila");
    emit estadoChanged();

    const Config disco = Config::leer(m_configPath);
    if (!(disco == m_config)) {
        m_config = disco;
        emit configChanged();
    }
}

void Backend::guardar(const Config &c) {
    QString error;
    m_errorGuardar = c.guardar(m_configPath, &error) ? QString()
        : tr("Cannot save the setting (%1). Your user must be in the wheel group.").arg(error);
    m_config = Config::leer(m_configPath);
    emit configChanged();
}

void Backend::setModo(const QString &modo) { Config c = m_config; c.modo = modo; guardar(c); }
void Backend::setRpmFijo(int rpm) { Config c = m_config; c.rpm = rpm; c.modo = "fijo"; guardar(c); }
void Backend::setSensor(const QString &sensor) { Config c = m_config; c.sensor = sensor; guardar(c); }
void Backend::setCurva(int inicio, int tope) { Config c = m_config; c.inicio = inicio; c.tope = tope; guardar(c); }
void Backend::setAlArrancar(const QString &valor) { Config c = m_config; c.alArrancar = valor; guardar(c); }
