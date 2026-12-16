#ifndef STATISTICSDATA_H
#define STATISTICSDATA_H

// Resultado de um calculo estatistico sobre um conjunto de amostras.
// Dicionario de classes: Capitulo 4 da monografia; estrutura:
// uml/classes.puml.
//
// Struct de dados pura (estereotipo <<struct>>) - sem metodos.
//
// count e a quantidade de amostras efetivamente consideradas no calculo,
// nao o tamanho do conjunto de entrada passado ao StatisticsService -
// apiGravity/depth sao optional<double>, amostras sem valor informado
// ficam de fora (mesma convencao de OilFilter/ComparisonService: ausencia
// de optional nao e 0.0). Quando count == 0, mean/stdDev/min/max ficam no
// valor neutro (0.0) - nao confundir com um resultado real.
struct StatisticsData
{
    double mean = 0.0;
    double stdDev = 0.0;
    double min = 0.0;
    double max = 0.0;
    int count = 0;
};

#endif // STATISTICSDATA_H
