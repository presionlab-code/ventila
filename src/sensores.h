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
    double maxima() const { return qMax(qMax(cpu, gpu()), memoria); }
};

// Reads the Apple SMC through the kernel's applesmc hwmon device and the
// Intel package temperature through coretemp. Tests pass a fake hwmon root.
class Sensores {
public:
    explicit Sensores(const QString &hwmonRoot = "/sys/class/hwmon");

    Lectura leer() const;
    // The fan is driven by raising its minimum: the SMC still speeds it up on
    // its own when it thinks it should, so a crash here can never slow it down.
    bool escribirMinimo(int rpm, QString *error = nullptr) const;
    QString dispositivo() const { return m_smc; }

    static int rpmMinimoDeFabrica() { return 790; }

private:
    QString buscar(const QString &nombre) const;
    double etiqueta(const QString &dir, const QStringList &etiquetas, bool maximo) const;

    QString m_root;
    QString m_smc;
    QString m_coretemp;
};
