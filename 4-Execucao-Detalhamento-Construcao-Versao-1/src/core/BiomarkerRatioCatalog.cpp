#include "BiomarkerRatioCatalog.h"

#include <cmath>
#include <limits>

namespace {
constexpr double kNaN = std::numeric_limits<double>::quiet_NaN();
}

void RatioInputs::set(const QString &fraction, const QString &name, double area)
{
    m_areas.insert(fraction + QLatin1Char('|') + name, area);
}

double RatioInputs::s(const QStringList &names, const QString &fraction) const
{
    auto state = [&](const QString &name, double &value) {
        const auto it = m_areas.constFind(fraction + QLatin1Char('|') + name);
        if (it == m_areas.constEnd() || !std::isfinite(it.value()))
            return 2;  // n.i.
        value = it.value();
        return value > 0 ? 0 : 1;  // 0 = valor, 1 = n.d.
    };
    if (names.size() == 1) {
        double v = 0;
        return state(names.first(), v) == 0 ? v : kNaN;
    }
    double sum = 0;
    for (const QString &name : names) {
        double v = 0;
        const int st = state(name, v);
        if (st == 2 || (st == 1 && fraction != QLatin1String("F1") && !m_ndAsZero))
            return kNaN;
        if (st == 0)
            sum += v;
    }
    return sum;
}

double RatioInputs::r(const QStringList &num, const QStringList &den, const QString &fraction) const
{
    const double a = s(num, fraction), b = s(den, fraction);
    if (!std::isfinite(b) || b == 0.0)
        return kNaN;
    return a / b;
}

const QVector<BiomarkerRatio> &BiomarkerRatioCatalog::ratios()
{
    static const QVector<BiomarkerRatio> kRatios = [] {
        QVector<BiomarkerRatio> list;
        addSimilarity(list);
        addSourceAndMaturity(list);
        addTypeAndWeathering(list);
        return list;
    }();
    return kRatios;
}

QString BiomarkerRatioCatalog::oilTypePurpose()
{
    return QStringLiteral("Tipo de óleo (cru x refinado)");
}

QString BiomarkerRatioCatalog::estimateSuffix()
{
    return QStringLiteral(" - estimativa (n.d. = 0 na soma)");
}

const BiomarkerRatio *BiomarkerRatioCatalog::find(const QString &name)
{
    for (const BiomarkerRatio &ratio : ratios())
        if (ratio.name == name)
            return &ratio;
    return nullptr;
}

QStringList BiomarkerRatioCatalog::purposes()
{
    QStringList list;
    for (const BiomarkerRatio &ratio : ratios())
        if (!list.contains(ratio.purpose))
            list << ratio.purpose;
    return list;
}
