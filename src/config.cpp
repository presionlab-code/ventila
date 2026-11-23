#include "config.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>

Config Config::leer(const QString &path, bool *existe) {
    Config c;
    QFile f(path);
    if (existe)
        *existe = f.exists();
    if (!f.open(QIODevice::ReadOnly))
        return c;
    const auto o = QJsonDocument::fromJson(f.readAll()).object();
    c.modo = o.value("modo").toString(c.modo);
    c.rpm = o.value("rpm").toInt(c.rpm);
    c.sensor = o.value("sensor").toString(c.sensor);
    c.inicio = o.value("inicio").toInt(c.inicio);
    c.tope = o.value("tope").toInt(c.tope);
    c.alArrancar = o.value("alArrancar").toString(c.alArrancar);
    return c.normalizada();
}

Config Config::normalizada() const {
    Config c = *this;
    static const QStringList modos{"auto", "fijo", "curva", "maximo"}, sensores{"cpu", "gpu", "memoria", "todos"};
    if (!modos.contains(c.modo)) c.modo = "curva";
    if (!sensores.contains(c.sensor)) c.sensor = "todos";
    if (c.alArrancar != "auto") c.alArrancar = "recordar";
    c.rpm = qBound(0, c.rpm, 10000);
    c.inicio = qBound(30, c.inicio, 90);
    c.tope = qBound(c.inicio + 5, c.tope, 100);
    return c;
}

bool Config::guardar(const QString &path, QString *error) const {
    const Config c = normalizada();
    QJsonObject o{{"modo", c.modo}, {"rpm", c.rpm}, {"sensor", c.sensor}, {"inicio", c.inicio}, {"tope", c.tope}, {"alArrancar", c.alArrancar}};
    QDir().mkpath(QFileInfo(path).absolutePath());
    QSaveFile f(path);
    // The service and the window share this file through the wheel group.
    if (!f.open(QIODevice::WriteOnly) || f.write(QJsonDocument(o).toJson()) < 0 || !f.commit()) {
        if (error) *error = f.errorString();
        return false;
    }
    QFile::setPermissions(path, QFile::ReadOwner | QFile::WriteOwner | QFile::ReadGroup | QFile::WriteGroup | QFile::ReadOther);
    return true;
}
