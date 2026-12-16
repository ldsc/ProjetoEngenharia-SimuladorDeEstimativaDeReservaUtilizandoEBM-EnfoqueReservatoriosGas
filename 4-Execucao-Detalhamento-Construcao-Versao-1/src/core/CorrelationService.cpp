#include "CorrelationService.h"

#include "CompoundMeasurement.h"
#include "GeochemistryService.h"
#include "Oil.h"
#include "OilRatio.h"
#include "OilService.h"

#include <algorithm>
#include <cmath>

namespace {
const QString kBaseArea = QStringLiteral("área");
const QString kBaseRatio = QStringLiteral("razão");
}

CorrelationService::CorrelationService(GeochemistryService *geochemistryService, OilService *oilService)
    : m_geochemistryService(geochemistryService)
    , m_oilService(oilService)
{
}

QVector<CorrelationResult> CorrelationService::findCorrelatedOils(int baseOilId,
    const QVector<QString> &biomarkers, const QString &base, int topN) const
{
    if (topN <= 0 || biomarkers.isEmpty())
        return {};

    const bool useRatio = (base == kBaseRatio);
    if (!useRatio && base != kBaseArea)
        return {};

    QVector<CorrelationResult> results;

    for (const auto &oil : m_oilService->getAllOils()) {
        if (oil->id() == baseOilId)
            continue;

        CorrelationResult candidate;
        candidate.oilId = oil->id();

        QVector<double> rsds;
        for (const QString &biomarker : biomarkers) {
            const std::optional<double> baseValue = useRatio
                ? valueForRatio(baseOilId, biomarker)
                : valueForCompound(baseOilId, biomarker);
            const std::optional<double> candidateValue = useRatio
                ? valueForRatio(oil->id(), biomarker)
                : valueForCompound(oil->id(), biomarker);

            if (!baseValue || !candidateValue) {
                candidate.excludedBiomarkers.append(biomarker);
                continue;
            }

            const double rsd = calculateRSD({*baseValue, *candidateValue});
            candidate.perBiomarkerRSD.insert(biomarker, rsd);
            candidate.perBiomarkerValue.insert(biomarker, *candidateValue);
            rsds.append(rsd);
        }

        // Todos os biomarcadores escolhidos faltaram nessa amostra - fora
        // do ranking inteiro, nao so do calculo de um biomarcador.
        if (rsds.isEmpty())
            continue;

        double sum = 0.0;
        for (double rsd : rsds)
            sum += rsd;
        candidate.averageRSD = sum / rsds.size();

        results.append(candidate);
    }

    std::sort(results.begin(), results.end(), [](const CorrelationResult &a, const CorrelationResult &b) {
        return a.averageRSD < b.averageRSD;
    });

    if (results.size() > topN)
        results.resize(topN);

    return results;
}

double CorrelationService::calculateRSD(const QVector<double> &values)
{
    if (values.isEmpty())
        return 0.0;

    double sum = 0.0;
    for (double v : values)
        sum += v;
    const double mean = sum / values.size();

    // Sem base de comparacao valida pra uma razao percentual (divisao por
    // zero) - mesma convencao de neutro-em-vez-de-indefinido de
    // StatisticsService/ComparisonService.
    if (mean == 0.0)
        return 0.0;

    double squaredDiffSum = 0.0;
    for (double v : values) {
        const double diff = v - mean;
        squaredDiffSum += diff * diff;
    }
    // Desvio padrao populacional (divide por N, nao N-1) - mesma
    // convencao de StatisticsService::computeStats (convencoes do projeto).
    const double stdDev = std::sqrt(squaredDiffSum / values.size());

    return (stdDev / mean) * 100.0;
}

QMap<QString, double> CorrelationService::valuesForOil(int oilId, const QVector<QString> &biomarkers,
    const QString &base) const
{
    QMap<QString, double> values;

    const bool useRatio = (base == kBaseRatio);
    if (!useRatio && base != kBaseArea)
        return values;

    for (const QString &biomarker : biomarkers) {
        const std::optional<double> value = useRatio
            ? valueForRatio(oilId, biomarker)
            : valueForCompound(oilId, biomarker);
        if (value)
            values.insert(biomarker, *value);
    }

    return values;
}

std::optional<double> CorrelationService::valueForCompound(int oilId, const QString &compoundName) const
{
    // Primeira ocorrencia vence se o nome se repetir entre FID e MS -
    // mesma escolha simples documentada em GeochemistryServiceFormula.cpp
    // (evaluateFormula), so que la e a ultima; sem UI pra desambiguar
    // ainda em nenhum dos dois casos.
    for (const auto &compound : m_geochemistryService->getCompounds(oilId)) {
        if (compound.compoundName == compoundName)
            return compound.area;
    }
    return std::nullopt;
}

std::optional<double> CorrelationService::valueForRatio(int oilId, const QString &formula) const
{
    // Prioridade pra uma OilRatio ja registrada com essa formula - caso
    // comum quando o valor vem de uma fonte externa (ex.: literatura,
    // Peters et al. 2005) sem os compostos brutos cadastrados pra
    // recalcular. Sem isso, essas amostras nunca apareceriam numa busca
    // de correlacao por razao (ver CorrelationService.h).
    for (const OilRatio &ratio : m_geochemistryService->getRatios(oilId)) {
        if (ratio.formula == formula)
            return ratio.value;
    }

    // Nenhuma razao registrada com essa formula - recalcula na hora a
    // partir dos compostos cadastrados. calculateRatio() nao devolve
    // optional - lastError() e como a gente distingue "resultado 0.0 de
    // verdade" de "formula nao calculavel pra essa amostra" (composto
    // ausente, por exemplo).
    const double value = m_geochemistryService->calculateRatio(oilId, formula);
    if (!m_geochemistryService->lastError().isEmpty())
        return std::nullopt;
    return value;
}
