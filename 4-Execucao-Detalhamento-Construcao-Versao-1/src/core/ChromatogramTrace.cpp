#include "ChromatogramTrace.h"

#include "ProfileReference.h"

#include <QDataStream>
#include <QIODevice>
#include <QSet>

namespace {
constexpr quint8 kVersion = 1;
constexpr int kFidStep = 6;

QVector<float> toFloat(const QVector<double> &values, int step)
{
    QVector<float> out;
    out.reserve(values.size() / step + 1);
    for (int i = 0; i < values.size(); i += step)
        out.append(static_cast<float>(values.at(i)));
    return out;
}
}

QByteArray ChromatogramTrace::encode(const Chromatogram &chromatogram)
{
    const int step = chromatogram.isFid ? kFidStep : 1;
    QSet<int> keep;
    if (!chromatogram.isFid)
        for (const auto &c : ProfileReference::msCompounds(chromatogram.fraction))
            keep.insert(c.ion);
    QByteArray raw;
    QDataStream out(&raw, QIODevice::WriteOnly);
    out.setVersion(QDataStream::Qt_6_0);
    out << kVersion << chromatogram.isFid << chromatogram.sampleName << chromatogram.fraction
        << toFloat(chromatogram.time, step);
    QMap<qint32, QVector<float>> channels;
    for (auto it = chromatogram.channels.cbegin(); it != chromatogram.channels.cend(); ++it)
        if (chromatogram.isFid || keep.contains(it.key()))
            channels.insert(it.key(), toFloat(it.value(), step));
    out << channels;
    return qCompress(raw, 6);
}

std::optional<Chromatogram> ChromatogramTrace::decode(const QByteArray &bytes)
{
    if (bytes.isEmpty())
        return std::nullopt;
    const QByteArray raw = qUncompress(bytes);
    QDataStream in(raw);
    in.setVersion(QDataStream::Qt_6_0);
    quint8 version = 0;
    Chromatogram c;
    QVector<float> time;
    QMap<qint32, QVector<float>> channels;
    in >> version >> c.isFid >> c.sampleName >> c.fraction >> time >> channels;
    if (version != kVersion || in.status() != QDataStream::Ok)
        return std::nullopt;
    c.time = QVector<double>(time.cbegin(), time.cend());
    for (auto it = channels.cbegin(); it != channels.cend(); ++it)
        c.channels.insert(it.key(), QVector<double>(it.value().cbegin(), it.value().cend()));
    return c;
}
