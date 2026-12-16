// Leitura do DATA.MS (GC-MS) de ChemStationReader. Separado de
// ChemStationReader.cpp so por tamanho de arquivo (convencoes do projeto: ~150
// linhas) - mesma classe, so a metade "espectrometro de massas".
#include "ChemStationReader.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QtEndian>

#include <cmath>

namespace {
template <typename T>
T readBig(const QByteArray &bytes, qsizetype offset)
{
    return qFromBigEndian<T>(reinterpret_cast<const uchar *>(bytes.constData() + offset));
}

QString reportField(const QString &text, const QString &key)
{
    const QRegularExpression re(QStringLiteral("(?m)^\\s*") + key + QStringLiteral("\\s*:\\s*(.*)$"));
    const QRegularExpressionMatch match = re.match(text);
    return match.hasMatch() ? match.captured(1).trimmed() : QString();
}
}

std::optional<Chromatogram> ChemStationReader::readMs(const QString &msFile, QString *errorMessage)
{
    auto fail = [&](const QString &text) {
        if (errorMessage)
            *errorMessage = text;
        return std::optional<Chromatogram>();
    };
    QFile file(msFile);
    if (!file.open(QIODevice::ReadOnly))
        return fail(QCoreApplication::translate("ChemStationReader", "Não foi possível abrir %1.").arg(msFile));
    const QByteArray bytes = file.readAll();
    if (bytes.size() < 0x200 || readBig<quint32>(bytes, 0) != 0x01320000u)
        return fail(QCoreApplication::translate("ChemStationReader",
            "%1 não é um DATA.MS do ChemStation em formato reconhecido.").arg(msFile));

    // Tipo do arquivo (string com o tamanho no 1o byte, em 0x4): o
    // "MSD Spectral File" (LC) guarda o numero de varreduras em outro lugar.
    const int typeLength = static_cast<uchar>(bytes.at(4));
    const bool isLc = bytes.mid(5, typeLength) == "MSD Spectral File";
    const quint32 scans = isLc ? readBig<quint32>(bytes, 0x116)
                               : qFromLittleEndian<quint16>(bytes.constData() + 0x142);
    qsizetype pos = qsizetype(readBig<quint16>(bytes, 0x10A)) * 2 - 2;

    // Primeira passada: tempos e pares (m/z nominal, intensidade) por varredura.
    QVector<double> times;
    QVector<QMap<int, double>> perScan;
    for (quint32 s = 0; s < scans; ++s) {
        if (pos + 18 > bytes.size())
            return fail(QCoreApplication::translate("ChemStationReader", "%1 está truncado.").arg(msFile));
        times.append(readBig<quint32>(bytes, pos + 2) / 60000.0);
        const quint16 pairs = readBig<quint16>(bytes, pos + 12);
        pos += 18;
        if (pos + qsizetype(pairs) * 4 + 10 > bytes.size())
            return fail(QCoreApplication::translate("ChemStationReader", "%1 está truncado.").arg(msFile));
        QMap<int, double> scan;
        for (quint16 p = 0; p < pairs; ++p, pos += 4) {
            // m/z gravado em passos de 0,05; agrupado por m/z nominal
            // (np.rint, arredondamento para o par - igual ao rainbow).
            const int ion = static_cast<int>(std::nearbyint(readBig<quint16>(bytes, pos) / 20.0));
            const quint16 encoded = readBig<quint16>(bytes, pos + 2);
            static const quint32 kPow8[4] = {1, 8, 64, 512};
            scan[ion] += double(kPow8[encoded >> 14] * quint32(encoded & 0x3fff));
        }
        pos += 10;
        perScan.append(scan);
    }

    Chromatogram chromatogram;
    chromatogram.time = times;
    for (const auto &scan : perScan)
        for (auto it = scan.cbegin(); it != scan.cend(); ++it)
            if (!chromatogram.channels.contains(it.key()))
                chromatogram.channels.insert(it.key(), QVector<double>(times.size(), 0.0));
    for (int s = 0; s < perScan.size(); ++s)
        for (auto it = perScan.at(s).cbegin(); it != perScan.at(s).cend(); ++it)
            chromatogram.channels[it.key()][s] = it.value();

    QFile report(QFileInfo(msFile).dir().filePath(QStringLiteral("Percent Report.txt")));
    if (report.open(QIODevice::ReadOnly)) {
        const QString text = QString::fromLatin1(report.readAll());
        chromatogram.sampleName = reportField(text, QStringLiteral("Sample"));
        chromatogram.method = QFileInfo(reportField(text, QStringLiteral("Method")).replace(QLatin1Char('\\'),
            QLatin1Char('/'))).fileName();
    }
    if (chromatogram.sampleName.isEmpty())
        chromatogram.sampleName = QFileInfo(msFile).dir().dirName();
    chromatogram.fraction = fractionFromName(chromatogram.sampleName, chromatogram.method);
    return chromatogram;
}
