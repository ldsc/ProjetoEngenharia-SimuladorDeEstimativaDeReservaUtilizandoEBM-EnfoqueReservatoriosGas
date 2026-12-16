#ifndef HIERARCHICALCLUSTERRESULT_H
#define HIERARCHICALCLUSTERRESULT_H

#include <QString>
#include <QVector>

// Um passo de fusão do agrupamento hierárquico (Ward.D2) -
// HierarchicalClusterService. Struct de dados pura (estereótipo
// <<struct>>), mesmo padrão de PcaResult/CorrelationResult.
struct ClusterMerge
{
    // Identificadores das duas partes que se uniram nesta fusão.
    // Convenção própria (equivalente em informação à do R - que usa
    // número negativo pra folha, positivo pra fusão anterior - mas mais
    // simples de indexar): 0..n-1 = folha (índice em
    // HierarchicalClusterResult::oilIds); n+i = resultado da fusão de
    // índice i em HierarchicalClusterResult::merges (0-indexado) - ou
    // seja, o "id" da fusão no passo i é n+i, disponível como lado de
    // fusões seguintes.
    int left = -1;
    int right = -1;

    // Distância (Ward.D2 - raiz quadrada do critério de Ward acumulado
    // NAQUELE passo, não o critério ao quadrado) em que a fusão ocorreu -
    // não decrescente ao longo de merges (Ward.D2 não produz inversão na
    // prática, mesma garantia do R).
    double height = 0.0;
};

struct HierarchicalClusterResult
{
    // Amostras incluídas, na ordem que corresponde aos índices de folha
    // (0..oilIds.size()-1) usados em ClusterMerge::left/right.
    QVector<int> oilIds;

    // Razões (fórmulas) usadas como variáveis - mesma interseção/
    // padronização de PcaResult::usedRatios (MultivariateMatrixBuilder).
    QVector<QString> usedRatios;

    // n-1 fusões, em ordem CRESCENTE de altura - estrutura completa do
    // dendrograma (não só o corte final em K clusters), pra desenhar
    // depois (Fase 10, tela do dendrograma ainda por vir).
    QVector<ClusterMerge> merges;
};

#endif // HIERARCHICALCLUSTERRESULT_H
