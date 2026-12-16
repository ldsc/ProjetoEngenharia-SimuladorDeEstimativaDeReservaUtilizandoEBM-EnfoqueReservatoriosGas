#include "ChemStationReader.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QtEndian>

#include <cmath>
#include <cstring>

namespace {
template <typename T>
T readBig(const QByteArray &bytes, qsizetype offset)
{
    return qFromBigEndian<T>(reinterpret_cast<const uchar *>(bytes.constData() + offset));
}

void setError(QString *errorMessage, const QString &text)
{
    if (errorMessage)
        *errorMessage = text;
}

// Primeira linha "chave : valor" de um texto de relatorio do ChemStation.
QString headerField(const QString &text, const QString &key)
{
    const QRegularExpression re(key + QStringLiteral("\\s*:\\s*(.*)"));
    const QRegularExpressionMatch match = re.match(text);
    return match.hasMatch() ? match.captured(1).trimmed() : QString();
}

QString readLatin1(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return {};
    return QString::fromLatin1(file.readAll().replace('\0', QByteArray()));
}
}

std::optional<Chromatogram> ChemStationReader::read(const QString &dPath, QString *errorMessage)
{
    const QFileInfo info(dPath);
    const QDir dir(info.isDir() ? dPath : info.absolutePath());
    if (dir.exists(QStringLiteral("FID1A.ch")))
        return readFid(dir.filePath(QStringLiteral("FID1A.ch")), errorMessage);
    if (dir.exists(QStringLiteral("DATA.MS")))
        return readMs(dir.filePath(QStringLiteral("DATA.MS")), errorMessage);
    setError(errorMessage, QCoreApplication::translate("ChemStationReader",
        "A pasta \"%1\" não tem FID1A.ch nem DATA.MS.").arg(dir.absolutePath()));
    return std::nullopt;
}

std::optional<Chromatogram> ChemStationReader::readFid(const QString &chFile, QString *errorMessage)
{
    QFile file(chFile);
    if (!file.open(QIODevice::ReadOnly)) {
        setError(errorMessage, QCoreApplication::translate("ChemStationReader",
            "Não foi possível abrir %1.").arg(chFile));
        return std::nullopt;
    }
    const QByteArray bytes = file.readAll();
    constexpr qsizetype kDataStart = 0x1800, kTimes = 0x116 + 4, kScale = 0x127C;
    const QByteArray head = bytes.mid(1, 3);
    if (bytes.size() <= kDataStart + 16 || (head != "179" && head != "181")) {
        setError(errorMessage, QCoreApplication::translate("ChemStationReader",
            "%1 não é um arquivo FID do ChemStation em formato reconhecido (179/181).").arg(chFile));
        return std::nullopt;
    }

    Chromatogram chromatogram;
    chromatogram.isFid = true;
    const double scale = readBig<double>(bytes, kScale);
    QVector<double> signal;
    if (head == "179") {
        const qsizetype count = (bytes.size() - kDataStart) / 8;
        signal.resize(count);
        for (qsizetype i = 0; i < count; ++i)
            signal[i] = qFromLittleEndian<double>(bytes.constData() + kDataStart + 8 * i) * scale;
    } else {
        // "181": dupla diferenca (rainbow decode_double_delta).
        qint64 value = 0, delta = 0;
        for (qsizetype pos = kDataStart; pos + 2 <= bytes.size();) {
            const qint16 step = readBig<qint16>(bytes, pos);
            pos += 2;
            if (step == 0x7fff && pos + 6 <= bytes.size()) {
                value = (qint64(readBig<qint16>(bytes, pos)) << 32) | readBig<quint32>(bytes, pos + 2);
                delta = 0;
                pos += 6;
            } else {
                delta += step;
                value += delta;
            }
            signal.append(double(value) * scale);
        }
    }
    const double start = readBig<float>(bytes, kTimes), end = readBig<float>(bytes, kTimes + 4);
    const double step = signal.size() > 1 ? (end - start) / (signal.size() - 1) : 0.0;
    chromatogram.time.resize(signal.size());
    for (qsizetype i = 0; i < signal.size(); ++i)
        chromatogram.time[i] = (start + i * step) / 60000.0;
    chromatogram.channels.insert(Chromatogram::kFidChannel, signal);

    const QString info = readLatin1(QFileInfo(chFile).dir().filePath(QStringLiteral("fileinfo.txt")));
    chromatogram.sampleName = headerField(info, QStringLiteral("Sample Name"));
    chromatogram.method = headerField(info, QStringLiteral("Method File"));
    if (chromatogram.sampleName.isEmpty())
        chromatogram.sampleName = QFileInfo(chFile).dir().dirName();
    return chromatogram;
}

QString ChemStationReader::fractionFromName(const QString &sampleName, const QString &method)
{
    const QString upper = sampleName.toUpper();
    if (upper.contains(QRegularExpression(QStringLiteral("\\bF2\\b|\\(F2\\)"))))
        return QStringLiteral("F2");
    if (upper.contains(QRegularExpression(QStringLiteral("\\bF1\\b|\\(F1\\)"))))
        return QStringLiteral("F1");
    return method.toUpper().contains(QStringLiteral("ARO")) ? QStringLiteral("F2") : QStringLiteral("F1");
}
