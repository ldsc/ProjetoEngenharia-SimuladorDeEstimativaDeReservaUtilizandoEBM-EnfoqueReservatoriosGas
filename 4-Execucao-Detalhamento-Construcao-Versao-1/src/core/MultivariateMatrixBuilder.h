#ifndef MULTIVARIATEMATRIXBUILDER_H
#define MULTIVARIATEMATRIXBUILDER_H

#include <Eigen/Dense>

#include <QMap>
#include <QString>
#include <QVector>
#include <optional>

class GeochemistryService;

// Monta e padroniza a matriz amostra x razao compartilhada por PcaService
// e HierarchicalClusterService (Fase 10) - evita duplicar a mesma lógica
// de interseção/padronização nos dois. Funções estáticas sem estado, não
// é um serviço de domínio propriamente dito - sem entrada própria no
// dicionário de classes (a padronização em si é documentada em
// PcaService/HierarchicalClusterService, os dois que a usam).
class MultivariateMatrixBuilder
{
public:
    // Formula -> valor, uma entrada por amostra em oilIds (primeira
    // ocorrência vence se a fórmula se repetir - mesmo critério de
    // CorrelationService::valueForRatio/valueForCompound).
    static QVector<QMap<QString, double>> loadRatiosPerOil(
        GeochemistryService *geochemistryService, const QVector<int> &oilIds);

    // Imputacao pela media da coluna (out/2026), como o script R do artigo
    // do MPB (18 de 1023 celulas preenchidas): com ela ligada,
    // intersectFormulas() aceita a razao presente em pelo menos
    // kMinimumCoverage das amostras (nao em todas) e a celula ausente vira
    // a media da coluna antes da padronizacao. Sem ela, com centenas de
    // amostras antigas importadas, um n.d. numa amostra so derrubava a
    // razao inteira. Escolha da tela (MultivariateAnalysisWidget), guardada
    // em QSettings ("analysis/imputeMissing").
    static constexpr double kMinimumCoverage = 0.7;
    static bool imputeMissing();
    static void setImputeMissing(bool enabled);
    // Quantas celulas a ultima buildStandardizedMatrix() preencheu.
    static int lastImputedCells();

    // Interseção (fórmulas presentes em TODAS as entradas - ou em
    // kMinimumCoverage delas, com imputacao), ordem alfabética. Menos de 2
    // entradas devolve lista vazia.
    static QVector<QString> intersectFormulas(const QVector<QMap<QString, double>> &perOilRatios);

    // Matriz n x p (n = perOilRatios.size(), p = usedRatios.size()) com
    // cada coluna padronizada (média 0, desvio padrão AMOSTRAL - N-1,
    // não populacional - é o que bate com R::scale()/prcomp(scale.=TRUE)
    // e com hclust() sobre dados escalados, confirmado contra o gabarito
    // do laboratório no PcaService antes de virar convenção compartilhada
    // aqui - exceção deliberada e documentada à convenção de desvio
    // padrão populacional do resto do projeto, convencoes do projeto, porque aqui o
    // objetivo é reproduzir numericamente uma ferramenta externa).
    //
    // nullopt (com errorMessage preenchido, se não nulo) se alguma coluna
    // tiver variância zero entre as amostras (divisão por zero) ou desvio
    // padrão não finito (algum valor NaN/infinito na coluna - achado C4).
    static std::optional<Eigen::MatrixXd> buildStandardizedMatrix(
        const QVector<QMap<QString, double>> &perOilRatios,
        const QVector<QString> &usedRatios,
        QString *errorMessage);
};

#endif // MULTIVARIATEMATRIXBUILDER_H
