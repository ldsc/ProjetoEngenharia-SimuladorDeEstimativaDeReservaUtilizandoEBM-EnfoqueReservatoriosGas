#ifndef MERGERESULT_H
#define MERGERESULT_H

#include <QMap>
#include <QString>

// Resultado de uma chamada a MergeService::mergeOils(). Dicionario de
// classes: Capitulo 4 da monografia.
//
// Struct de dados pura (estereotipo <<struct>> no uml/classes.puml) -
// mesma convencao de OilFilter/DatabaseProfile.
struct MergeResult
{
    // Quantas amostras foram efetivamente mescladas no banco atual. Zero
    // quando a mesclagem inteira falhou e foi revertida - ver
    // MergeService::lastError() nesse caso.
    int mergedCount = 0;

    // Nome original -> nome final, so para as amostras que precisaram
    // ser renomeadas por ja existir uma amostra com o mesmo nome no
    // banco atual.
    QMap<QString, QString> renamed;
};

#endif // MERGERESULT_H
