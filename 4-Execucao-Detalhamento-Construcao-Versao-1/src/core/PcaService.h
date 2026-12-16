#ifndef PCASERVICE_H
#define PCASERVICE_H

#include "PcaResult.h"

#include <QString>
#include <QVector>
#include <optional>

class GeochemistryService;

// Analise de Componentes Principais (PCA) sobre um conjunto de amostras,
// a partir das OilRatio ja armazenadas. Dicionario de classes: Capitulo 4
// da monografia; estrutura: uml/classes.puml.
//
// Sem repositorio proprio - calculo sob demanda, nao persiste nada (mesmo
// padrao de CorrelationService/ComparisonService/StatisticsService).
// GeochemistryService nao e' dono.
//
// Fase 10: servico + tela (MultivariateAnalysisWidget, aba "Analise
// Multivariada" da MainWindow) - validado contra o gabarito do R
// (Resultado_HCA_PCA.xlsx, 31 amostras do TCC).
class PcaService
{
public:
    explicit PcaService(GeochemistryService *geochemistryService);

    // Razoes (formulas de OilRatio) em comum entre TODAS as amostras em
    // oilIds, ordem alfabetica - mesma interseccao usada internamente por
    // computePca(), exposta pra UI popular a lista de checkboxes de
    // razoes ANTES de calcular, sem duplicar a logica aqui (mesma ideia
    // de intersecao ja usada pro radar - CorrelationDialog - so que la e'
    // por eixo/gap, aqui a variavel inteira precisa existir em toda
    // amostra). oilIds com menos de 2 ids devolve lista vazia.
    //
    // Compartilhada com HierarchicalClusterService::commonRatios() via
    // MultivariateMatrixBuilder - mesmo criterio de interseccao pros dois.
    QVector<QString> commonRatios(const QVector<int> &oilIds) const;

    // Monta a matriz amostra x razao usando GeochemistryService::getRatios()
    // - so razoes (por formula) que TODAS as amostras em oilIds tem em
    // comum entram na matriz; nenhuma pra fora do conjunto e' descartada
    // parcialmente (diferente do radar, que mantem o eixo e so interrompe
    // a serie do candidato faltante - aqui a variavel inteira precisa
    // existir em toda amostra, PCA nao aceita valor faltante).
    //
    // preferredRatios (opcional): quando nao vazio, restringe ainda mais
    // a interseccao acima a so essas formulas (usado pela UI pra deixar o
    // usuario desmarcar razoes individuais da lista de comuns antes de
    // calcular - ex.: testar sem uma razao sensivel a intemperismo,
    // mesma ideia do PCA "recalcitrante" do script R). Formula em
    // preferredRatios que nao esta na interseccao e' ignorada (nunca
    // adiciona variavel fora do que e' comum a todas as amostras).
    //
    // Cada coluna e' padronizada (media 0, desvio padrao AMOSTRAL - N-1,
    // nao populacional - ver MultivariateMatrixBuilder.h: e' o que bate
    // com prcomp(scale.=TRUE) do R, confirmado contra o gabarito. Excecao
    // deliberada e documentada a convencao de desvio padrao populacional
    // do resto do projeto - convencoes do projeto - porque aqui o objetivo e'
    // reproduzir numericamente uma ferramenta externa, nao calcular RSD
    // proprio). Decomposicao em autovalores/autovetores da matriz de
    // covariancia via Eigen::SelfAdjointEigenSolver.
    //
    // nullopt (com lastError() preenchido) se: menos de 2 oilIds, nenhuma
    // razao em comum entre todas, menos de 2 razoes em comum depois de
    // aplicar preferredRatios (PCA precisa de pelo menos 2 variaveis), ou
    // alguma razao em comum com variancia zero entre as amostras
    // selecionadas (nao da pra padronizar - divisao por zero).
    std::optional<PcaResult> computePca(const QVector<int> &oilIds,
        const QVector<QString> &preferredRatios = {}) const;

    QString lastError() const { return m_lastError; }

private:
    GeochemistryService *m_geochemistryService;
    mutable QString m_lastError;
};

#endif // PCASERVICE_H
