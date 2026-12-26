#include "sensores.h"

#include <QDir>
#include <QFile>

static QString leerTexto(const QString &path) {
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? QString::fromUtf8(f.readAll()).trimmed() : QString();
}

Sensores::Sensores(const QString &hwmonRoot) : m_root(hwmonRoot) {
    m_smc = buscar("applesmc");
    m_coretemp = buscar("coretemp");
}

QString Sensores::buscar(const QString &nombre) const {
    const auto entradas = QDir(m_root).entryList(QDir::Dirs | QDir::NoDotAndDotDot | QDir::System);
    for (const auto &e : entradas)
        if (leerTexto(m_root + "/" + e + "/name") == nombre)
            return m_root + "/" + e;
    return {};
}

// The SMC exposes about a hundred temperatures named by four-letter keys
// (TG0D is the first GPU die, TM1a a memory module). Unplugged sensors read
// -127 °C, so anything below -50 is treated as missing.
double Sensores::etiqueta(const QString &dir, const QStringList &etiquetas, bool maximo) const {
    double mejor = -1;
    const auto archivos = QDir(dir).entryList({"temp*_label"}, QDir::Files | QDir::System);
    for (const auto &a : archivos) {
        const QString clave = leerTexto(dir + "/" + a);
        bool coincide = false;
        for (const auto &e : etiquetas)
            if (e.endsWith('*') ? clave.startsWith(e.chopped(1)) : clave == e)
                coincide = true;
        if (!coincide)
            continue;
        bool ok = false;
        const double grados = leerTexto(dir + "/" + QString(a).replace("_label", "_input")).toDouble(&ok) / 1000.0;
        if (!ok || grados < -50 || grados > 150)
            continue;
        if (mejor < 0 || (maximo && grados > mejor))
            mejor = grados;
        if (!maximo)
            break;
    }
    return mejor;
}

Lectura Sensores::leer() const {
    Lectura l;
    if (m_smc.isEmpty())
        return l;
    l.rpm = leerTexto(m_smc + "/fan1_input").toInt();
    l.rpmMinimo = leerTexto(m_smc + "/fan1_min").toInt();
    l.rpmMaximo = leerTexto(m_smc + "/fan1_max").toInt();
    l.rpmHardMin = rpmMinimoDeFabrica();
    // The CPU: the hottest core from coretemp, or the SMC's own reading.
    l.cpu = m_coretemp.isEmpty() ? -1 : etiqueta(m_coretemp, {"Package id 0", "Core*"}, true);
    if (l.cpu < 0)
        l.cpu = etiqueta(m_smc, {"TCXc", "TC0P"}, true);
    // Each GPU's die, read by the SMC, so it works even when a GPU's driver did not start.
    l.gpu1 = etiqueta(m_smc, {"TG0D"}, false);
    l.gpu2 = etiqueta(m_smc, {"TG1D"}, false);
    // The hottest memory sensor: the RAM shares the central heat sink with everything else.
    l.memoria = etiqueta(m_smc, {"TM*"}, true);
    l.valida = l.rpmMaximo > 0;
    return l;
}

bool Sensores::escribir(const QString &archivo, int valor, QString *error) const {
    QFile f(m_smc + "/" + archivo);
    // Unbuffered, so an error from the SMC shows up here and not on close.
    if (m_smc.isEmpty() || !f.open(QIODevice::WriteOnly | QIODevice::Unbuffered) || f.write(QByteArray::number(valor)) < 0) {
        if (error)
            *error = m_smc.isEmpty() ? "applesmc not found" : f.errorString();
        return false;
    }
    return true;
}

bool Sensores::escribirMinimo(int rpm, QString *error) const { return escribir("fan1_min", rpm, error); }

bool Sensores::admiteManual() const {
    return !m_smc.isEmpty() && QFile::exists(m_smc + "/pwm1_enable") && QFile::exists(m_smc + "/fan1_target");
}

bool Sensores::escribirManual(int rpm, QString *error) const {
    // pwm1_enable: 1 is manual, 2 is the SMC. The SMC may take the fan back
    // (after a suspend, for one), so both are checked on every call.
    if (leerTexto(m_smc + "/pwm1_enable") != "1" && !escribir("pwm1_enable", 1, error))
        return false;
    if (leerTexto(m_smc + "/fan1_target").toInt() != rpm && !escribir("fan1_target", rpm, error)) {
        liberar();
        return false;
    }
    return true;
}

bool Sensores::liberar(QString *error) const {
    if (!admiteManual() || leerTexto(m_smc + "/pwm1_enable") == "2")
        return true;
    return escribir("pwm1_enable", 2, error);
}
