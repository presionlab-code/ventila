#pragma once

#include <QString>

// What the user chose. Saved by the window, read by the service.
struct Config {
    // auto: the SMC decides alone. fijo: a constant speed. curva: speed follows
    // a temperature between `inicio` and `tope`. maximo: the fan at full speed.
    QString modo = "curva";
    int rpm = 1400;
    // Which temperature drives the curve: cpu, gpu, memoria, or todos (the hottest).
    QString sensor = "todos";
    int inicio = 55;
    int tope = 80;
    // At boot: "recordar" keeps the last mode, "auto" starts in automatic.
    QString alArrancar = "recordar";

    bool operator==(const Config &o) const {
        return modo == o.modo && rpm == o.rpm && sensor == o.sensor && inicio == o.inicio && tope == o.tope && alArrancar == o.alArrancar;
    }

    static Config leer(const QString &path, bool *existe = nullptr);
    // Written beside the file, then renamed, so the service never reads half a file.
    bool guardar(const QString &path, QString *error = nullptr) const;
    Config normalizada() const;
};
