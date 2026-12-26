#pragma once

#include <QElapsedTimer>
#include <QObject>
#include <QTimer>

#include "config.h"
#include "sensores.h"

namespace Control {
// Above this temperature the fan goes to full speed whatever the mode says.
constexpr double kSeguridad = 88.0;

double temperatura(const Config &c, const Lectura &l);
// The speed asked of the fan for this config and these readings (fan1_min).
int objetivo(const Config &c, const Lectura &l);
// Fixed and by-temperature take the fan from the SMC, but only while every
// part can be read; otherwise the SMC decides and only the minimum is raised.
bool manual(const Config &c, const Lectura &l);
// The slowest speed allowed in manual: from 70 °C it climbs to full at 85 °C,
// because the SMC no longer speeds the fan up by itself.
int pisoTermico(const Lectura &l);
// Speeds up at once, slows down at most `paso` rpm per tick, so the fan
// doesn't pump up and down with every small change in temperature.
int suavizar(int anterior, int nuevo, int paso = 120);
}

// The background service: every two seconds it reads the sensors, applies the
// chosen mode, and publishes what it sees for the window and the bar.
class Servicio : public QObject {
    Q_OBJECT
public:
    Servicio(const QString &configPath, const QString &estadoPath, const QString &hwmonRoot = "/sys/class/hwmon",
             QObject *parent = nullptr);
    void iniciar();
    void detener();
    void paso();

private:
    void publicar(const Lectura &l, int objetivo, bool manual, const QString &error);

    QString m_configPath, m_estadoPath;
    Sensores m_sensores;
    Config m_config;
    QTimer m_timer;
    int m_ultimo = 0;
};
