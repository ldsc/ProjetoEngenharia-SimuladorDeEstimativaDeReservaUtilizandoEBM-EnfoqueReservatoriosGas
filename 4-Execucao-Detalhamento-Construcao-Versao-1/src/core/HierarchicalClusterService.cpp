#include "HierarchicalClusterService.h"

#include "MultivariateMatrixBuilder.h"

#include <Eigen/Dense>

#include <QCoreApplication>
#include <QMap>
#include <QSet>

#include <algorithm>
#include <cmath>
#include <limits>

namespace {
// Coeficientes de Lance-Williams (a_i, a_j, b, c) por metodo de ligacao -
// ver racional completo no .h. Ward.D2 opera sobre distancia AO QUADRADO
// (N = n_i+n_j+n_k); os outros tres operam sobre distancia euclidiana
// NAO elevada ao quadrado (formulas classicas de livro-texto, Lance &
// Williams 1967).
struct LanceWilliamsCoefficients
{
    double aI;
    double aJ;
    double b;
    double c;
};

LanceWilliamsCoefficients linkageCoefficients(HierarchicalClusterService::LinkageMethod method,
    int sizeI, int sizeJ, int sizeK)
{
    using Method = HierarchicalClusterService::LinkageMethod;
    const double n = static_cast<double>(sizeI + sizeJ + sizeK);
    switch (method) {
    case Method::WardD2:
        return { (sizeI + sizeK) / n, (sizeJ + sizeK) / n, -static_cast<double>(sizeK) / n, 0.0 };
    case Method::Average:
        return { static_cast<double>(sizeI) / (sizeI + sizeJ), static_cast<double>(sizeJ) / (sizeI + sizeJ), 0.0, 0.0 };
    case Method::Complete:
        return { 0.5, 0.5, 0.0, 0.5 };
    case Method::Single:
        return { 0.5, 0.5, 0.0, -0.5 };
    }
    return { 0.5, 0.5, 0.0, 0.0 }; // inalcancavel - silencia aviso de compilador
}
}

HierarchicalClusterService::HierarchicalClusterService(GeochemistryService *geochemistryService)
    : m_geochemistryService(geochemistryService)
{
}

QVector<QString> HierarchicalClusterService::commonRatios(const QVector<int> &oilIds) const
{
    if (oilIds.size() < 2)
        return {};
    return MultivariateMatrixBuilder::intersectFormulas(
        MultivariateMatrixBuilder::loadRatiosPerOil(m_geochemistryService, oilIds));
}

std::optional<HierarchicalClusterResult> HierarchicalClusterService::computeClusters(
    const QVector<int> &oilIds, const QVector<QString> &preferredRatios, LinkageMethod method) const
{
    m_lastError.clear();

    if (oilIds.size() < 2) {
        m_lastError = QCoreApplication::translate("HierarchicalClusterService",
            "Agrupamento hierárquico precisa de pelo menos 2 amostras.");
        return std::nullopt;
    }

    const QVector<QMap<QString, double>> perOilRatios =
        MultivariateMatrixBuilder::loadRatiosPerOil(m_geochemistryService, oilIds);
    QVector<QString> usedRatios = MultivariateMatrixBuilder::intersectFormulas(perOilRatios);

    // preferredRatios so RESTRINGE a interseccao (nunca adiciona formula
    // fora do que e' comum a todas as amostras) - mesmo racional de
    // PcaService::computePca().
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
        m_lastError = QCoreApplication::translate("HierarchicalClusterService",
            "Menos de 2 razões em comum entre as amostras selecionadas - "
            "agrupamento hierárquico precisa de pelo menos 2 variáveis.");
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
    const bool isWard = (method == LinkageMethod::WardD2);

    // Ward.D2 opera sobre distancia euclidiana AO QUADRADO (ver racional
    // no .h - confirmado linha a linha contra hclust.f do R antes de
    // implementar); os outros tres metodos operam sobre a distancia
    // euclidiana normal (nao elevada ao quadrado).
    Eigen::MatrixXd dist = Eigen::MatrixXd::Zero(n, n);
    for (int i = 0; i < n; ++i) {
        for (int j = i + 1; j < n; ++j) {
            double d = (X.row(i) - X.row(j)).squaredNorm();
            if (!isWard)
                d = std::sqrt(d);
            dist(i, j) = d;
            dist(j, i) = d;
        }
    }

    // clusterId[i]: id (folha 0..n-1, ou n+step de uma fusao anterior) que
    // a linha/coluna i de sqDist representa NO MOMENTO - ao fundir dois
    // clusters, um dos dois indices (bestA) vira o representante do
    // cluster fundido e reusa a propria linha/coluna (tecnica usual pra
    // nao precisar realocar a matriz a cada passo); o outro (bestB) e'
    // marcado inativo.
    QVector<int> clusterId(n);
    QVector<int> clusterSize(n, 1);
    QVector<bool> active(n, true);
    for (int i = 0; i < n; ++i)
        clusterId[i] = i;

    HierarchicalClusterResult result;
    result.oilIds = oilIds;
    result.usedRatios = usedRatios;
    result.merges.reserve(n - 1);

    for (int step = 0; step < n - 1; ++step) {
        int bestA = -1;
        int bestB = -1;
        double bestDist = std::numeric_limits<double>::max();
        if (!findClosestPair(dist, active, &bestA, &bestB, &bestDist)) {
            m_lastError = QCoreApplication::translate("HierarchicalClusterService",
                "Nenhuma distância finita entre os grupos restantes (passo %1) - "
                "a matriz tem valor não finito, agrupamento interrompido.").arg(step + 1);
            return std::nullopt;
        }

        ClusterMerge merge;
        merge.left = clusterId[bestA];
        merge.right = clusterId[bestB];
        // Raiz quadrada so na altura REPORTADA deste passo, so pro
        // Ward.D2 (a matriz dist continua em espaco ao quadrado pras
        // proximas iteracoes - mesmo comportamento de hclust.f: DMIN =
        // dsqrt(DMIN) so pro CRIT armazenado, nao pro array DISS
        // inteiro). Os outros tres metodos ja trabalham em espaco normal
        // (nao-quadrado) o tempo todo, sem essa raiz aqui.
        merge.height = isWard ? std::sqrt(std::max(0.0, bestDist)) : bestDist;
        result.merges.append(merge);

        const int newId = n + step;
        const int sizeA = clusterSize[bestA];
        const int sizeB = clusterSize[bestB];

        // Recorrencia de Lance-Williams (coeficientes dependem do metodo
        // - ver linkageCoefficients() acima e racional no .h):
        // D(novo,k) = a_i*D(a,k) + a_j*D(b,k) + b*D(a,b) + c*|D(a,k)-D(b,k)|.
        for (int k = 0; k < n; ++k) {
            if (!active[k] || k == bestA || k == bestB)
                continue;
            const int sizeK = clusterSize[k];
            const double dAK = dist(bestA, k);
            const double dBK = dist(bestB, k);
            const LanceWilliamsCoefficients c = linkageCoefficients(method, sizeA, sizeB, sizeK);
            const double updated = c.aI * dAK + c.aJ * dBK + c.b * bestDist + c.c * std::abs(dAK - dBK);
            dist(bestA, k) = updated;
            dist(k, bestA) = updated;
        }

        clusterId[bestA] = newId;
        clusterSize[bestA] = sizeA + sizeB;
        active[bestB] = false;
    }

    return result;
}

bool HierarchicalClusterService::findClosestPair(const Eigen::MatrixXd &dist, const QVector<bool> &active,
    int *bestA, int *bestB, double *bestDist)
{
    *bestA = -1;
    *bestB = -1;
    *bestDist = std::numeric_limits<double>::max();
    const int n = static_cast<int>(dist.rows());
    for (int i = 0; i < n; ++i) {
        if (!active[i])
            continue;
        for (int j = i + 1; j < n; ++j) {
            if (!active[j])
                continue;
            if (dist(i, j) < *bestDist) {
                *bestDist = dist(i, j);
                *bestA = i;
                *bestB = j;
            }
        }
    }
    // Achado C4: comparacao com NaN (e infinito < max) e' sempre falsa - se
    // nenhuma distancia ativa for finita, o par continua -1 e quem chama
    // indexaria clusterId[-1]. Devolve false em vez disso.
    return *bestA >= 0 && *bestB >= 0;
}

QVector<int> HierarchicalClusterService::cutTree(const HierarchicalClusterResult &result, int k)
{
    const int n = result.oilIds.size();
    if (k <= 0 || k > n || result.merges.size() != n - 1)
        return {};

    // Union-Find sobre os ids 0..(n + merges.size() - 1) (folhas +
    // fusoes) - aplica so as primeiras (n-k) fusoes, ja em ordem
    // crescente de altura (equivalente ao cutree() do R: corta a arvore
    // "mais cedo", antes das ultimas k-1 fusoes que juntariam tudo num
    // unico cluster).
    const int totalNodes = n + result.merges.size();
    QVector<int> parent(totalNodes);
    for (int i = 0; i < totalNodes; ++i)
        parent[i] = i;

    auto find = [&parent](int x) {
        while (parent[x] != x) {
            parent[x] = parent[parent[x]];
            x = parent[x];
        }
        return x;
    };

    const int mergesToApply = n - k;
    for (int i = 0; i < mergesToApply; ++i) {
        const ClusterMerge &merge = result.merges.at(i);
        const int rootLeft = find(merge.left);
        const int rootRight = find(merge.right);
        if (rootLeft != rootRight)
            parent[rootRight] = rootLeft;

        // O id resultante desta fusao (n+i, ver ClusterMerge::left/right
        // no .h) precisa entrar no MESMO componente - fusoes seguintes
        // podem referencia-lo diretamente como left/right, e sem unir
        // esse id aqui o union-find nao teria como saber que ele
        // pertence ao grupo {merge.left, merge.right} recem-unido (find()
        // nele devolveria so ele mesmo, nunca unido a nada).
        parent[find(n + i)] = find(merge.left);
    }

    // Rotulo por ordem de primeira aparicao ao varrer as folhas (0..n-1)
    // na ordem de oilIds - arbitrario mas deterministico (ver racional no
    // .h: permutacao de rotulo nao importa pra quem compara agrupamento).
    QMap<int, int> rootToLabel;
    QVector<int> labels(n);
    int nextLabel = 1;
    for (int i = 0; i < n; ++i) {
        const int root = find(i);
        if (!rootToLabel.contains(root))
            rootToLabel.insert(root, nextLabel++);
        labels[i] = rootToLabel.value(root);
    }
    return labels;
}
