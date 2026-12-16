#include "ComparisonService.h"
#include "OilService.h"

#include <QPair>
#include <algorithm>
#include <cmath>

namespace {
// Constantes de normalizacao pra transformar uma diferenca numerica em uma
// "proximidade" de 0 a 1 - primeira aproximacao, ajustavel conforme
// calibracao com amostras reais do laboratorio. Nao ha formula definida em
// convencoes do projeto/Planejamento.md/monografia, so "indice numerico de
// similaridade" - a escolha do calculo em si e desta implementacao.
constexpr double kApiGravityRange = 15.0;    // graus API
constexpr double kDepthRange = 2000.0;       // metros
constexpr double kDiscoveryYearRange = 50.0; // anos

constexpr double kVerySimilarThreshold = 0.85;
constexpr double kSimilarThreshold = 0.60;
constexpr double kSlightlySimilarThreshold = 0.35;
// Com menos criterios que isto a nota nao e' classificada.
constexpr int kMinimumCriteria = 3;

double closeness(double diff, double range)
{
    return std::max(0.0, 1.0 - std::abs(diff) / range);
}
}

ComparisonService::ComparisonService(OilService *oilService)
    : m_oilService(oilService)
{
}

double ComparisonService::calculateSimilarityScore(const Oil &o1, const Oil &o2, int *criteria) const
{
    double total = 0.0;
    int count = 0;

    auto addCategorical = [&total, &count](const QString &a, const QString &b) {
        if (a.isEmpty() && b.isEmpty())
            return;
        total += (a == b) ? 1.0 : 0.0;
        ++count;
    };
    addCategorical(o1.country(), o2.country());
    addCategorical(o1.type(), o2.type());
    // "Pendente" e' ausencia de avaliacao, nao uma coincidencia.
    const QString pending = QStringLiteral("Pendente");
    if (o1.status() != pending && o2.status() != pending)
        addCategorical(o1.status(), o2.status());

    // discoveryYear 0 = nao informado; so entra quando os dois tem ano.
    if (o1.discoveryYear() > 0 && o2.discoveryYear() > 0) {
        total += closeness(o1.discoveryYear() - o2.discoveryYear(), kDiscoveryYearRange);
        ++count;
    }

    // apiGravity/depth sao optional<double> - so entram na media quando as
    // duas amostras tem valor; nao confundir "nao informado" com 0.0.
    if (o1.apiGravity() && o2.apiGravity()) {
        total += closeness(*o1.apiGravity() - *o2.apiGravity(), kApiGravityRange);
        ++count;
    }
    if (o1.depth() && o2.depth()) {
        total += closeness(*o1.depth() - *o2.depth(), kDepthRange);
        ++count;
    }

    if (criteria)
        *criteria = count;
    return count > 0 ? total / count : 0.0;
}

QMap<QString, double> ComparisonService::calculatePropertyDifferences(const Oil &o1, const Oil &o2) const
{
    // So as propriedades numericas citadas no dicionario de classes (grau
    // API, profundidade, ano) - diferenca absoluta. optional ausente em
    // qualquer um dos dois lados = propriedade fica de fora do mapa, nao
    // vira 0.0.
    QMap<QString, double> differences;

    if (o1.discoveryYear() > 0 && o2.discoveryYear() > 0)
        differences.insert(QStringLiteral("discoveryYear"),
            std::abs(static_cast<double>(o1.discoveryYear() - o2.discoveryYear())));

    if (o1.apiGravity() && o2.apiGravity())
        differences.insert(QStringLiteral("apiGravity"), std::abs(*o1.apiGravity() - *o2.apiGravity()));

    if (o1.depth() && o2.depth())
        differences.insert(QStringLiteral("depth"), std::abs(*o1.depth() - *o2.depth()));

    return differences;
}

ComparisonResult ComparisonService::compareOils(const Oil &o1, const Oil &o2) const
{
    ComparisonResult result;
    result.similarity = calculateSimilarityScore(o1, o2, &result.criteria);
    result.differences = calculatePropertyDifferences(o1, o2);
    result.sufficient = result.criteria >= kMinimumCriteria;
    result.classification = !result.sufficient ? QStringLiteral("Dados insuficientes")
                                                               : classify(result.similarity);
    return result;
}

QVector<std::shared_ptr<Oil>> ComparisonService::findSimilarOils(const Oil &base, int limit) const
{
    if (limit <= 0)
        return {};

    QVector<QPair<double, std::shared_ptr<Oil>>> scored;
    for (const auto &oil : m_oilService->getAllOils()) {
        if (oil->id() == base.id())
            continue;
        scored.append({calculateSimilarityScore(base, *oil), oil});
    }

    std::sort(scored.begin(), scored.end(), [](const auto &a, const auto &b) {
        return a.first > b.first;
    });
    if (scored.size() > limit)
        scored.resize(limit);

    QVector<std::shared_ptr<Oil>> results;
    results.reserve(scored.size());
    for (const auto &pair : scored)
        results.append(pair.second);
    return results;
}

QString ComparisonService::classify(double similarity) const
{
    if (similarity >= kVerySimilarThreshold)
        return QStringLiteral("Muito Similares");
    if (similarity >= kSimilarThreshold)
        return QStringLiteral("Similares");
    if (similarity >= kSlightlySimilarThreshold)
        return QStringLiteral("Pouco Similares");
    return QStringLiteral("Diferentes");
}
