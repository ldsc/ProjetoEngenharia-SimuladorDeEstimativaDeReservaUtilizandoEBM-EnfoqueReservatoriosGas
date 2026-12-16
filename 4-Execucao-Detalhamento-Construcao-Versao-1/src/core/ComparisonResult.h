#ifndef COMPARISONRESULT_H
#define COMPARISONRESULT_H

#include <QMap>
#include <QString>

// Resultado de uma comparacao entre duas amostras de oleo. Dicionario de
// classes: Capitulo 4 da monografia; estrutura: uml/classes.puml.
//
// Struct de dados pura (estereotipo <<struct>>), sem metodos.
struct ComparisonResult
{
    double similarity = 0.0;
    QMap<QString, double> differences;
    QString classification;
    int criteria = 0; // quantos criterios entraram na similaridade
    bool sufficient = false; // false = a similaridade nao deve ser exibida
};

#endif // COMPARISONRESULT_H
