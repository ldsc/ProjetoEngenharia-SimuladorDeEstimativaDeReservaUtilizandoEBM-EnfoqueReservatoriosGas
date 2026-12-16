#ifndef HIERARCHICALCLUSTERSERVICE_H
#define HIERARCHICALCLUSTERSERVICE_H

#include "HierarchicalClusterResult.h"

#include <Eigen/Core>

#include <QString>
#include <QVector>
#include <optional>

class GeochemistryService;

// Agrupamento hierárquico aglomerativo (HCA) sobre um conjunto de
// amostras, a partir das OilRatio já armazenadas - distância euclidiana
// entre cada par na matriz padronizada, seguida de uma ligação
// (LinkageMethod). Dicionário de classes: Capítulo 4 da monografia;
// estrutura: uml/classes.puml.
//
// Ward.D2 (não "ward.D" genérico!) - distinção proposital do R
// (Murtagh & Legendre 2014): ward.D2 eleva as distâncias AO QUADRADO
// antes de aplicar a recorrência de Lance-Williams (a_i=(n_i+n_k)/N,
// a_j=(n_j+n_k)/N, b=-n_k/N, c=0, N=n_i+n_j+n_k) - só assim a
// recorrência corresponde de fato ao critério de variância mínima de
// Ward (1963); "ward.D" aplica a mesma recorrência direto sobre
// distâncias NÃO elevadas ao quadrado, o que dá um resultado válido mas
// que não é o critério de Ward de verdade. A altura reportada em cada
// fusão é a raiz quadrada do valor acumulado NAQUELE passo - as
// atualizações internas seguintes continuam em espaço ao quadrado (ver
// hclust.f do R, confirmado linha a linha antes de implementar, não
// assumido).
//
// Average/Complete/Single (Fase 10, tela): mesma recorrência de
// Lance-Williams, mas sobre a distância euclidiana NÃO elevada ao
// quadrado (diferente do Ward.D2) - a_i/a_j/b/c variam por método, ver
// linkageCoefficients() no .cpp. Único VALIDADO contra o gabarito do
// laboratório é o Ward.D2 (ver Planejamento.md) - os outros três ficam
// disponíveis na tela sem essa validação externa, mesma matemática
// padrão de livro-texto (Lance & Williams 1967), só sem comparação
// contra uma referência real do laboratório ainda.
//
// Mesma padronização de PcaService (z-score, desvio padrão AMOSTRAL -
// N-1) via MultivariateMatrixBuilder compartilhado - não duplica a
// lógica de interseção/padronização aqui.
//
// Sem repositório próprio - cálculo sob demanda, não persiste nada
// (mesmo padrão de PcaService/CorrelationService).
//
// Fase 10: serviço + tela (MultivariateAnalysisWidget/DendrogramView,
// sub-aba "Dendrograma" da aba "Análise Multivariada") - Ward.D2
// validado contra o gabarito do R (Resultado_HCA_PCA.xlsx, coluna
// Cluster_HCA, 31 amostras do TCC).
class HierarchicalClusterService
{
public:
    enum class LinkageMethod {
        WardD2,   // unico validado contra o gabarito do laboratorio
        Average,  // UPGMA - media das distancias entre os dois grupos
        Complete, // distancia = a MAIOR entre qualquer par dos dois grupos
        Single,   // distancia = a MENOR entre qualquer par dos dois grupos
    };

    explicit HierarchicalClusterService(GeochemistryService *geochemistryService);

    // Mesma interseção de PcaService::commonRatios() (compartilhada via
    // MultivariateMatrixBuilder) - exposta pelo mesmo motivo (popular a
    // lista de checkboxes de razões na futura tela, sem recalcular tudo).
    QVector<QString> commonRatios(const QVector<int> &oilIds) const;

    // Distância euclidiana entre cada par de amostras na matriz
    // padronizada, seguida da ligação escolhida (method) - devolve a
    // estrutura de fusão COMPLETA (n-1 passos), não só o corte final
    // (ver cutTree()).
    //
    // preferredRatios: mesmo racional de PcaService::computePca() -
    // restringe a interseção de razões comuns, nunca a extrapola.
    //
    // nullopt (com lastError() preenchido) nos mesmos casos de
    // PcaService::computePca(): menos de 2 oilIds, menos de 2 razões em
    // comum (depois de aplicar preferredRatios, se informado), alguma
    // razão em comum com variância zero ou valor não finito entre as
    // amostras selecionadas, ou nenhuma distância finita num passo da
    // fusão (findClosestPair() - achado C4).
    std::optional<HierarchicalClusterResult> computeClusters(const QVector<int> &oilIds,
        const QVector<QString> &preferredRatios = {}, LinkageMethod method = LinkageMethod::WardD2) const;

    // Corta a árvore de fusões em k clusters (equivalente ao cutree() do
    // R) - aplica só as primeiras (n-k) fusões de result.merges (já vêm
    // em ordem crescente de altura) e devolve o rótulo de cluster (1..k)
    // de cada amostra, na MESMA ordem de result.oilIds (mesmo padrão de
    // PcaResult::scores). Rótulos são arbitrários (atribuídos por ordem
    // de primeira aparição em oilIds) - não correspondem necessariamente
    // aos números que o R escolheria pro mesmo agrupamento; só a
    // AGREGAÇÃO em si (quais amostras ficam juntas) é comparável entre
    // as duas, não o rótulo numérico (permutação de rótulo é esperada e
    // sem significado).
    //
    // k <= 0, k > número de amostras, ou result com uma estrutura de
    // fusão incompleta (merges.size() != oilIds.size()-1) devolve vetor
    // vazio.
    static QVector<int> cutTree(const HierarchicalClusterResult &result, int k);

    // Par ativo (bestA < bestB) de menor distância em dist (matriz
    // quadrada, simétrica) - a busca de cada passo de computeClusters().
    // false, com bestA/bestB = -1, se nenhum par ativo tiver distância
    // menor que o maior double (todas NaN/infinito, ou menos de 2 ativos)
    // - achado C4: antes quem chamava indexava clusterId[-1]. Pública e
    // estática pra ser testável com matriz sintética, já que com as guardas
    // de entrada (GeochemistryService, MultivariateMatrixBuilder) uma
    // distância não finita não chega aqui pelo fluxo normal.
    static bool findClosestPair(const Eigen::MatrixXd &dist, const QVector<bool> &active,
        int *bestA, int *bestB, double *bestDist);

    QString lastError() const { return m_lastError; }

private:
    GeochemistryService *m_geochemistryService;
    mutable QString m_lastError;
};

#endif // HIERARCHICALCLUSTERSERVICE_H
