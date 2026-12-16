#include "PcaService.h"

#include "MultivariateMatrixBuilder.h"

#include <Eigen/Dense>

#include <QCoreApplication>
#include <QSet>

#include <algorithm>

PcaService::PcaService(GeochemistryService *geochemistryService)
    : m_geochemistryService(geochemistryService)
{
}

QVector<QString> PcaService::commonRatios(const QVector<int> &oilIds) const
{
    if (oilIds.size() < 2)
        return {};
    return MultivariateMatrixBuilder::intersectFormulas(
        MultivariateMatrixBuilder::loadRatiosPerOil(m_geochemistryService, oilIds));
}

std::optional<PcaResult> PcaService::computePca(const QVector<int> &oilIds,
    const QVector<QString> &preferredRatios) const
{
    m_lastError.clear();

    if (oilIds.size() < 2) {
        m_lastError = QCoreApplication::translate("PcaService", "PCA precisa de pelo menos 2 amostras.");
        return std::nullopt;
    }

    const QVector<QMap<QString, double>> perOilRatios =
        MultivariateMatrixBuilder::loadRatiosPerOil(m_geochemistryService, oilIds);
    QVector<QString> usedRatios = MultivariateMatrixBuilder::intersectFormulas(perOilRatios);

    // preferredRatios so RESTRINGE a interseccao (nunca adiciona formula
    // fora do que e' comum a todas as amostras) - ver racional no .h.
    if (!preferredRatios.isEmpty()) {
        const QSet<QString> preferredSet(preferredRatios.begin(), preferredRatios.end());
        QVector<QString> restricted;
        for (const QString &formula : usedRatios) {
            if (preferredSet.contains(formula))
                restricted.append(formula);
        }
        usedRatios = restricted;
    }

    if (usedRatios.size() < 2) {
        m_lastError = QCoreApplication::translate("PcaService",
            "Menos de 2 razões em comum entre as amostras selecionadas - "
            "PCA precisa de pelo menos 2 variáveis.");
        return std::nullopt;
    }

    QString buildError;
    const auto maybeX = MultivariateMatrixBuilder::buildStandardizedMatrix(perOilRatios, usedRatios, &buildError);
    if (!maybeX) {
        m_lastError = buildError;
        return std::nullopt;
    }
    const Eigen::MatrixXd &X = *maybeX;

    const int n = oilIds.size();
    const int p = usedRatios.size();

    // Matriz de covariancia (= matriz de correlacao dos dados originais,
    // ja que X esta padronizada) - divisor N-1, convencao amostral usual
    // (nao afeta os autovetores/scores, so a escala dos autovalores usada
    // pra variancia explicada).
    const Eigen::MatrixXd covariance = (X.transpose() * X) / static_cast<double>(n - 1);

    Eigen::SelfAdjointEigenSolver<Eigen::MatrixXd> solver(covariance);
    if (solver.info() != Eigen::Success) {
        m_lastError = QCoreApplication::translate("PcaService",
            "Falha ao decompor a matriz de covariância em autovalores/autovetores.");
        return std::nullopt;
    }

    // SelfAdjointEigenSolver devolve em ordem CRESCENTE - PC1 e' o maior
    // autovalor, entao inverte.
    Eigen::VectorXd eigenvalues = solver.eigenvalues().reverse();
    Eigen::MatrixXd eigenvectors = solver.eigenvectors().rowwise().reverse();

    const int numComponents = std::min(n - 1, p);

    const Eigen::MatrixXd componentVectors = eigenvectors.leftCols(numComponents);
    const Eigen::MatrixXd scoreMatrix = X * componentVectors; // n x numComponents

    const double totalVariance = eigenvalues.sum();

    PcaResult result;
    result.oilIds = oilIds;
    result.usedRatios = usedRatios;

    result.scores.resize(n);
    for (int i = 0; i < n; ++i) {
        result.scores[i].resize(numComponents);
        for (int k = 0; k < numComponents; ++k)
            result.scores[i][k] = scoreMatrix(i, k);
    }

    result.explainedVarianceRatio.resize(numComponents);
    for (int k = 0; k < numComponents; ++k)
        result.explainedVarianceRatio[k] = totalVariance > 0.0 ? eigenvalues(k) / totalVariance : 0.0;

    return result;
}
