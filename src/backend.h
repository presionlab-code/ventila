#pragma once

#include <QObject>
#include <QTimer>

#include "config.h"

// The window's side: shows what the service publishes and saves what the user picks.
class Backend : public QObject {
    Q_OBJECT
    Q_PROPERTY(int rpm READ rpm NOTIFY estadoChanged)
    Q_PROPERTY(int objetivo READ objetivo NOTIFY estadoChanged)
    Q_PROPERTY(int rpmMin READ rpmMin NOTIFY estadoChanged)
    Q_PROPERTY(int rpmMax READ rpmMax NOTIFY estadoChanged)
    Q_PROPERTY(double cpu READ cpu NOTIFY estadoChanged)
    Q_PROPERTY(double gpu1 READ gpu1 NOTIFY estadoChanged)
    Q_PROPERTY(double gpu2 READ gpu2 NOTIFY estadoChanged)
    Q_PROPERTY(double memoria READ memoria NOTIFY estadoChanged)
    Q_PROPERTY(bool seguridad READ seguridad NOTIFY estadoChanged)
    Q_PROPERTY(bool servicio READ servicio NOTIFY estadoChanged)
    Q_PROPERTY(QString error READ error NOTIFY estadoChanged)
    Q_PROPERTY(QString modo READ modo NOTIFY configChanged)
    Q_PROPERTY(int rpmFijo READ rpmFijo NOTIFY configChanged)
    Q_PROPERTY(QString sensor READ sensor NOTIFY configChanged)
    Q_PROPERTY(int inicio READ inicio NOTIFY configChanged)
    Q_PROPERTY(int tope READ tope NOTIFY configChanged)
    Q_PROPERTY(QString alArrancar READ alArrancar NOTIFY configChanged)
    Q_PROPERTY(QString errorGuardar READ errorGuardar NOTIFY configChanged)

public:
    explicit Backend(const QString &configPath = rutaConfig(), const QString &estadoPath = rutaEstado(), QObject *parent = nullptr);

    static QString rutaConfig();
    static QString rutaEstado();

    int rpm() const { return m_rpm; }
    int objetivo() const { return m_objetivo; }
    int rpmMin() const { return m_rpmMin; }
    int rpmMax() const { return m_rpmMax; }
    double cpu() const { return m_cpu; }
    double gpu1() const { return m_gpu1; }
    double gpu2() const { return m_gpu2; }
    double memoria() const { return m_memoria; }
    bool seguridad() const { return m_seguridad; }
    bool servicio() const { return m_servicio; }
    QString error() const { return m_error; }
    QString modo() const { return m_config.modo; }
    int rpmFijo() const { return m_config.rpm; }
    QString sensor() const { return m_config.sensor; }
    int inicio() const { return m_config.inicio; }
    int tope() const { return m_config.tope; }
    QString alArrancar() const { return m_config.alArrancar; }
    QString errorGuardar() const { return m_errorGuardar; }

    Q_INVOKABLE void setModo(const QString &modo);
    Q_INVOKABLE void setRpmFijo(int rpm);
    Q_INVOKABLE void setSensor(const QString &sensor);
    Q_INVOKABLE void setCurva(int inicio, int tope);
    Q_INVOKABLE void setAlArrancar(const QString &valor);
    Q_INVOKABLE void refrescar();

signals:
    void estadoChanged();
    void configChanged();

private:
    void guardar(const Config &c);

    QString m_configPath, m_estadoPath;
    Config m_config;
    QTimer m_timer;
    int m_rpm = 0, m_objetivo = 0, m_rpmMin = 790, m_rpmMax = 2229;
    double m_cpu = -1, m_gpu1 = -1, m_gpu2 = -1, m_memoria = -1;
    bool m_seguridad = false, m_servicio = false;
    QString m_error, m_errorGuardar;
};
