#include "OriginSearchService.h"

#include "BiomarkerRatioCatalog.h"
#include "GeochemistryService.h"
#include "Oil.h"
#include "OilService.h"
#include "ReferenceLibrary.h"
#include "ReferenceLibraryService.h"

#include <QCoreApplication>
#include <QHash>
#include <QMap>

#include <algorithm>
#include <cmath>

namespace {
using Values = QHash<QString, double>;

std::optional<std::pair<double, int>> pearson(const Values &a, const Values &b, int minRatios)
{
    QVector<double> x, y;
    for (auto it = a.constBegin(); it != a.constEnd(); ++it)
        if (b.contains(it.key())) {
            x.append(it.value());
            y.append(b.value(it.key()));
        }
    const int n = x.size();
    if (n < minRatios)
        return std::nullopt;
    double mx = 0, my = 0;
    for (int i = 0; i < n; ++i) {
        mx += x[i];
        my += y[i];
    }
    mx /= n;
    my /= n;
    double sxy = 0, sxx = 0, syy = 0;
    for (int i = 0; i < n; ++i) {
        sxy += (x[i] - mx) * (y[i] - my);
        sxx += (x[i] - mx) * (x[i] - mx);
        syy += (y[i] - my) * (y[i] - my);
    }
    if (sxx <= 0 || syy <= 0)
        return std::nullopt;
    return std::make_pair(sxy / std::sqrt(sxx * syy), n);
}
}

OriginSearchService::OriginSearchService(OilService *oilService, GeochemistryService *geochemistryService)
    : m_oilService(oilService)
    , m_geochemistryService(geochemistryService)
{
}

QStringList OriginSearchService::similarityRatios()
{
    QStringList names;
    for (const BiomarkerRatio &r : BiomarkerRatioCatalog::ratios())
        if (r.purpose.startsWith(QLatin1String("Similaridade")))
            names << r.name;
    for (const QString &n : ReferenceLibrary::comparableRatios())
        if (!names.contains(n))
            names << n;
    return names;
}

QHash<int, OriginSearchService::Values> OriginSearchService::standardizedRatios() const
{
    const QStringList wanted = similarityRatios();
    QHash<int, Values> raw;
    for (const auto &oil : m_oilService->getAllOils())
        for (const OilRatio &r : m_geochemistryService->getRatios(oil->id()))
            if (std::isfinite(r.value) && wanted.contains(r.formula))
                raw[oil->id()].insert(r.formula, r.value);
    // z-score de cada razao sobre todas as amostras que a tem
    QHash<int, Values> z;
    for (const QString &name : wanted) {
        double sum = 0, sum2 = 0;
        int n = 0;
        for (const Values &v : raw)
            if (v.contains(name)) {
                sum += v.value(name);
                sum2 += v.value(name) * v.value(name);
                ++n;
            }
        if (n < 3)
            continue;
        const double mean = sum / n, sd = std::sqrt(std::max(0.0, (sum2 - n * mean * mean) / (n - 1)));
        if (sd <= 1e-12)
            continue;
        for (auto it = raw.constBegin(); it != raw.constEnd(); ++it)
            if (it.value().contains(name))
                z[it.key()].insert(name, (it.value().value(name) - mean) / sd);
    }
    // amostra com razoes mas nenhuma padronizavel continua "presente" (vazia)
    for (auto it = raw.constBegin(); it != raw.constEnd(); ++it)
        z[it.key()];
    return z;
}

OriginSearchResult OriginSearchService::search(int oilId, const QVector<int> &referenceOilIds, int minRatios)
{
    return searchIn(standardizedRatios(), oilId, referenceOilIds, minRatios);
}

QHash<int, OriginSearchResult> OriginSearchService::searchMany(const QVector<int> &oilIds, int minRatios, int keep)
{
    QHash<int, OriginSearchResult> out;
    const QHash<int, Values> z = standardizedRatios();
    for (int id : oilIds) {
        OriginSearchResult r = searchIn(z, id, {}, minRatios);
        if (!r.error.isEmpty() || r.matches.isEmpty())
            continue;
        if (r.matches.size() > keep)
            r.matches.resize(keep);
        out.insert(id, r);
    }
    return out;
}

QString OriginSearchService::neighborType(const OriginSearchResult &result)
{
    QMap<QString, int> votes;
    int voters = 0;
    for (const SimilarityMatch &m : result.matches) {
        if (voters == 3 || m.r < 0.80)
            break;
        if (m.type.isEmpty() || m.type == QLatin1String("Outro"))
            continue;
        ++votes[m.type];
        ++voters;
    }
    const auto top = std::max_element(votes.constBegin(), votes.constEnd());
    if (top != votes.constEnd() && top.value() >= 2 && 2 * top.value() > voters)
        return top.key();
    return {};
}

QStringList OriginSearchService::describeBatch(const QVector<int> &oilIds, QHash<int, QString> *neighborTypes)
{
    QStringList lines;
    const QHash<int, OriginSearchResult> found = searchMany(oilIds);
    for (int id : oilIds) {
        if (!found.contains(id))
            continue;
        const auto oil = m_oilService->getOilById(id);
        const OriginSearchResult &r = found.value(id);
        QStringList top;
        for (int i = 0; i < r.matches.size() && i < 3; ++i)
            top << QStringLiteral("%1 [%2] r=%3").arg(r.matches.at(i).name, r.matches.at(i).type)
                       .arg(r.matches.at(i).r, 0, 'f', 2);
        const QString byNeighbors = neighborType(r);
        if (neighborTypes && !byNeighbors.isEmpty())
            neighborTypes->insert(id, byNeighbors);
        lines << QStringLiteral("%1 (%2): %3 | %4%5").arg(oil ? oil->name() : QString::number(id),
            oil ? oil->type() : QString(), top.join(QStringLiteral("; ")), r.suggestion,
            byNeighbors.isEmpty() ? QString() : QStringLiteral(" | vizinhos: %1").arg(byNeighbors));
    }
    return lines;
}

OriginSearchResult OriginSearchService::searchIn(const QHash<int, Values> &z, int oilId,
    const QVector<int> &referenceOilIds, int minRatios) const
{
    OriginSearchResult result;
    if (!z.contains(oilId)) {
        result.error = QCoreApplication::translate("OriginSearchService",
            "A amostra não tem razões de similaridade (terpanos, esteranos) registradas.");
        return result;
    }
    if (referenceOilIds.size() >= 2) {
        double lo = 1.0, hi = -1.0;
        for (int i = 0; i < referenceOilIds.size(); ++i)
            for (int j = i + 1; j < referenceOilIds.size(); ++j)
                if (const auto p = pearson(z.value(referenceOilIds[i]), z.value(referenceOilIds[j]), minRatios)) {
                    lo = std::min(lo, p->first);
                    hi = std::max(hi, p->first);
                }
        if (lo <= hi)
            result.range = std::make_pair(lo, hi);
    }
    for (const auto &oil : m_oilService->getAllOils()) {
        if (oil->id() == oilId)
            continue;
        const auto p = pearson(z.value(oilId), z.value(oil->id()), minRatios);
        if (!p)
            continue;
        SimilarityMatch m;
        m.oilId = oil->id();
        m.name = oil->name();
        m.country = oil->country();
        m.basin = oil->basin();
        m.type = oil->type();
        m.libraryOil = ReferenceLibraryService::isLibraryOil(oil->name());
        m.r = p->first;
        m.ratioCount = p->second;
        m.withinRange = result.range && m.r >= result.range->first;
        result.matches.append(m);
    }
    std::sort(result.matches.begin(), result.matches.end(),
        [](const SimilarityMatch &a, const SimilarityMatch &b) { return a.r > b.r; });
    if (result.matches.isEmpty()) {
        result.error = QCoreApplication::translate("OriginSearchService",
            "Nenhuma amostra do banco tem %1 ou mais razões em comum com esta.").arg(minRatios);
        return result;
    }
    // Origem: bacia mais frequente entre as 5 mais parecidas de bacia
    // conhecida que passam no criterio (dentro da faixa das referencias;
    // sem faixa, r >= 0,5). So indica com 2 votos ou mais e maioria - um
    // vizinho isolado de r baixo nao vira "origem".
    QMap<QString, int> votes;
    int counted = 0;
    for (const SimilarityMatch &m : result.matches) {
        if (counted == 5)
            break;
        if (m.basin.isEmpty() || !(result.range ? m.withinRange : m.r >= 0.5))
            continue;
        ++votes[m.basin + QStringLiteral(" (") + m.country + QLatin1Char(')')];
        ++counted;
    }
    const SimilarityMatch &best = result.matches.first();
    result.suggestion = QCoreApplication::translate("OriginSearchService", "Mais parecida: %1 (r = %2, %3 razões).")
                            .arg(best.name).arg(best.r, 0, 'f', 2).arg(best.ratioCount);
    const auto top = std::max_element(votes.constBegin(), votes.constEnd());
    if (top != votes.constEnd() && top.value() >= 2 && 2 * top.value() > counted)
        result.suggestion += QLatin1Char(' ') + QCoreApplication::translate("OriginSearchService",
            "Das %1 mais parecidas de bacia conhecida, %2 são de %3: perfil compatível com essa origem "
            "(indicação, não atribuição).").arg(counted).arg(top.value()).arg(top.key());
    else
        result.suggestion += QLatin1Char(' ') + QCoreApplication::translate("OriginSearchService",
            "Nenhuma bacia reúne a maioria das amostras de origem conhecida suficientemente parecidas: "
            "origem não indicada.");
    return result;
}
