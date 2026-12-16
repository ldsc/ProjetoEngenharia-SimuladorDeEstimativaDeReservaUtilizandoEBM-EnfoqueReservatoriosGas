#include "MultivariateMatrixBuilder.h"

#include "GeochemistryService.h"
#include "OilRatio.h"

#include <QCoreApplication>
#include <QSet>
#include <QSettings>

#include <algorithm>
#include <cmath>

QVector<QMap<QString, double>> MultivariateMatrixBuilder::loadRatiosPerOil(
    GeochemistryService *geochemistryService, const QVector<int> &oilIds)
{
    QVector<QMap<QString, double>> perOilRatios;
    perOilRatios.reserve(oilIds.size());
    for (int oilId : oilIds) {
        QMap<QString, double> ratios;
        for (const OilRatio &ratio : geochemistryService->getRatios(oilId)) {
            if (!ratios.contains(ratio.formula))
                ratios.insert(ratio.formula, ratio.value);
        }
        perOilRatios.append(ratios);
    }
    return perOilRatios;
}

namespace {
int g_lastImputedCells = 0;
const QString kImputeKey = QStringLiteral("analysis/imputeMissing");
}

bool MultivariateMatrixBuilder::imputeMissing()
{
    return QSettings().value(kImputeKey, true).toBool();
}

void MultivariateMatrixBuilder::setImputeMissing(bool enabled)
{
    QSettings().setValue(kImputeKey, enabled);
}

int MultivariateMatrixBuilder::lastImputedCells()
{
    return g_lastImputedCells;
}

QVector<QString> MultivariateMatrixBuilder::intersectFormulas(
    const QVector<QMap<QString, double>> &perOilRatios)
{
    if (perOilRatios.size() < 2)
        return {};

    if (imputeMissing()) {
        QMap<QString, int> counts;
        for (const auto &ratios : perOilRatios)
            for (auto it = ratios.cbegin(); it != ratios.cend(); ++it)
                ++counts[it.key()];  // nao finito conta como presente: e' recusado depois (achado C4)
        QVector<QString> kept;
        for (auto it = counts.cbegin(); it != counts.cend(); ++it)
            if (it.value() >= 2 && it.value() >= kMinimumCoverage * perOilRatios.size())
                kept.append(it.key());
        return kept;  // QMap: ja em ordem alfabetica
    }

    QSet<QString> common;
    for (const QString &formula : perOilRatios.first().keys())
        common.insert(formula);
    for (int i = 1; i < perOilRatios.size(); ++i) {
        QSet<QString> present;
        for (const QString &formula : perOilRatios.at(i).keys())
            present.insert(formula);
        common.intersect(present);
    }

    QVector<QString> sorted(common.begin(), common.end());
    std::sort(sorted.begin(), sorted.end());
    return sorted;
}

std::optional<Eigen::MatrixXd> MultivariateMatrixBuilder::buildStandardizedMatrix(
    const QVector<QMap<QString, double>> &perOilRatios, const QVector<QString> &usedRatios,
    QString *errorMessage)
{
    const int n = perOilRatios.size();
    const int p = usedRatios.size();

    Eigen::MatrixXd X(n, p);
    g_lastImputedCells = 0;
    for (int j = 0; j < p; ++j) {
        double sum = 0.0;
        int present = 0;
        for (int i = 0; i < n; ++i) {
            const auto it = perOilRatios.at(i).constFind(usedRatios.at(j));
            if (it != perOilRatios.at(i).constEnd() && std::isfinite(it.value())) {
                sum += it.value();
                ++present;
            }
        }
        const double mean = present > 0 ? sum / present : 0.0;
        for (int i = 0; i < n; ++i) {
            // So a razao AUSENTE e' imputada (so acontece com a imputacao
            // ligada - sem ela intersectFormulas() so devolve as presentes
            // em todas). Valor presente nao finito segue como esta e a
            // padronizacao abaixo recusa a coluna (achado C4).
            const auto it = perOilRatios.at(i).constFind(usedRatios.at(j));
            const bool has = it != perOilRatios.at(i).constEnd();
            X(i, j) = has ? it.value() : mean;
            g_lastImputedCells += has ? 0 : 1;
        }
    }

    // Padronização por coluna: média 0, desvio padrão AMOSTRAL (N-1) - ver
    // racional no .h.
    for (int j = 0; j < p; ++j) {
        const double mean = X.col(j).mean();
        const double variance = (X.col(j).array() - mean).square().sum() / (n - 1);
        const double stdDev = std::sqrt(variance);
        // Achado C4: stdDev == 0.0 e' falso pra NaN, e um valor nao finito
        // na coluna (inf - inf na media, ou quadrado que estoura) vira NaN
        // ou infinito aqui - atravessava a guarda e contaminava a matriz.
        if (!std::isfinite(stdDev)) {
            if (errorMessage) {
                *errorMessage = QCoreApplication::translate("MultivariateMatrixBuilder",
                    "Razão \"%1\" tem valor não finito (NaN ou infinito) entre as amostras "
                    "selecionadas - não dá para padronizar.").arg(usedRatios.at(j));
            }
            return std::nullopt;
        }
        if (stdDev == 0.0) {
            if (errorMessage) {
                *errorMessage = QStringLiteral("Razão \"%1\" tem variância zero entre as amostras "
                    "selecionadas - não dá para padronizar (divisão por zero).").arg(usedRatios.at(j));
            }
            return std::nullopt;
        }
        X.col(j) = (X.col(j).array() - mean) / stdDev;
    }

    return X;
}
