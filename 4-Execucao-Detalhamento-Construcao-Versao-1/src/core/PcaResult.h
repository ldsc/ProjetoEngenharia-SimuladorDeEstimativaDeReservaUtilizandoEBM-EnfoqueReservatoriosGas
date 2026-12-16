#ifndef PCARESULT_H
#define PCARESULT_H

#include <QString>
#include <QVector>

// Resultado de uma Analise de Componentes Principais (PCA) sobre um
// conjunto de amostras - PcaService (Fase 10). Struct de dados pura
// (estereotipo <<struct>>), mesmo padrao de CorrelationResult/
// StatisticsData.
struct PcaResult
{
    // Mesma ordem/tamanho de PcaService::computePca(oilIds) - scores[i]
    // corresponde a oilIds[i].
    QVector<int> oilIds;

    // Formulas de OilRatio usadas como variaveis (colunas) - so as que
    // TODAS as amostras selecionadas tem em comum, em ordem alfabetica
    // (determinismo; PCA e' invariante a ordem de variavel).
    QVector<QString> usedRatios;

    // scores[i][k] = escore da amostra i no componente principal k
    // (k=0 -> PC1, k=1 -> PC2, ...). Numero de componentes =
    // min(amostras - 1, variaveis) - mesmo criterio do prcomp() do R.
    QVector<QVector<double>> scores;

    // Fracao da variancia total explicada por cada componente (soma = 1.0
    // somando todos os componentes retornados), mesma ordem de scores[i].
    QVector<double> explainedVarianceRatio;
};

#endif // PCARESULT_H
