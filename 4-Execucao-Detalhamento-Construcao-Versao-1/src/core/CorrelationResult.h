#ifndef CORRELATIONRESULT_H
#define CORRELATIONRESULT_H

#include <QMap>
#include <QString>
#include <QVector>

// Resultado da correlacao de uma amostra candidata com a amostra base, em
// CorrelationService::findCorrelatedOils(). Dicionario de classes:
// Capitulo 4 da monografia; estrutura: uml/classes.puml.
//
// Struct de dados pura (estereotipo <<struct>>) - sem metodos.
//
// perBiomarkerRSD e perBiomarkerValue so tem entrada pros biomarcadores que
// existiam nos dois lados (base e candidata) - os que faltaram estao em
// excludedBiomarkers e nao entram na media (averageRSD).
struct CorrelationResult
{
    int oilId = -1;
    double averageRSD = 0.0;
    QMap<QString, double> perBiomarkerRSD;
    // Valor bruto de cada biomarcador NESTA amostra candidata (nao da
    // base - ver CorrelationService::valuesForOil() pro equivalente da
    // amostra base). Usado pelo grafico radar do CorrelationDialog (Fase
    // 10); nao existia antes disso, so a media agregada (averageRSD) era
    // exposta.
    QMap<QString, double> perBiomarkerValue;
    QVector<QString> excludedBiomarkers;
};

#endif // CORRELATIONRESULT_H
