#pragma once

#include <QString>

// One snapshot of the machine: fan speeds and the temperatures that matter.
// A temperature of -1 means the sensor isn't there (a GPU without its driver,
// a board without memory sensors), never zero degrees.
struct Lectura {
    int rpm = 0;
    int rpmMinimo = 0;   // what the SMC is asked to keep at least (fan1_min)
    int rpmHardMin = 790; // the fan's own floor; it cannot spin slower
    int rpmMaximo = 0;
    double cpu = -1;
    double gpu1 = -1;
    double gpu2 = -1;
    double memoria = -1;
    bool valida = false;

    double gpu() const { return qMax(gpu1, gpu2); }
    // Every part that heats up can be read. Without this the SMC keeps the fan.
    bool completa() const { return cpu >= 0 && gpu1 >= 0 && gpu2 >= 0 && memoria >= 0; }
    double maxima() const { return qMax(qMax(cpu, gpu()), memoria); }
};

// Reads the Apple SMC through the kernel's applesmc hwmon device and the
// Intel package temperature through coretemp. Tests pass a fake hwmon root.
class Sensores {
public:
    explicit Sensores(const QString &hwmonRoot = "/sys/class/hwmon");

    Lectura leer() const;
    // Raising the minimum leaves the SMC free to go faster on its own.
    bool escribirMinimo(int rpm, QString *error = nullptr) const;
    // Manual control: the SMC obeys this speed, up or down. Needed when it holds
    // the fan at full speed because it lost some of its own sensors.
    bool admiteManual() const;
    bool escribirManual(int rpm, QString *error = nullptr) const;
    // Hands the fan back to the SMC. Safe to call at any time.
    bool liberar(QString *error = nullptr) const;
    QString dispositivo() const { return m_smc; }

    static int rpmMinimoDeFabrica() { return 790; }

private:
    bool escribir(const QString &archivo, int valor, QString *error) const;
    QString buscar(const QString &nombre) const;
    double etiqueta(const QString &dir, const QStringList &etiquetas, bool maximo) const;

    QString m_root;
    QString m_smc;
    QString m_coretemp;
};
