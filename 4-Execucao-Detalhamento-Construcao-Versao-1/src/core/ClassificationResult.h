#ifndef CLASSIFICATIONRESULT_H
#define CLASSIFICATIONRESULT_H

#include <QDateTime>
#include <QString>

// Classificacao atribuida a uma amostra de oleo. Dicionario de classes:
// Capitulo 4 da monografia; estrutura: uml/classes.puml.
//
// Struct de dados pura (estereotipo <<struct>>) - sem metodos.
//
// Convencao de "ainda nao classificada": category vazia e classifiedAt
// invalido (QDateTime() default) - e o que ClassificationRepository::
// getClassification() devolve quando nao ha registro pra aquela amostra,
// em vez de um ponteiro nulo/optional (o puml declara o retorno como
// ClassificationResult por valor, nao um tipo anulavel).
struct ClassificationResult
{
    QString category;
    QString notes;
    QDateTime classifiedAt;
};

#endif // CLASSIFICATIONRESULT_H
