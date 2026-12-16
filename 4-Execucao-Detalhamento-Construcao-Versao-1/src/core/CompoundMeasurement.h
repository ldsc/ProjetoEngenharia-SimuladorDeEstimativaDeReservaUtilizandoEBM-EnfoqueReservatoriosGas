#ifndef COMPOUNDMEASUREMENT_H
#define COMPOUNDMEASUREMENT_H

#include <QString>
#include <optional>

// Medicao de um composto quimico identificado em uma amostra de oleo, com
// sua abundancia obtida por cromatografia. Dicionario de classes: Capitulo
// 4 da monografia; estrutura: uml/classes.puml.
//
// Struct de dados pura (estereotipo <<struct>>) - sem metodos.
//
// id: nao esta no uml/classes.puml (so os atributos de dominio estao la),
// mas GeochemistryRepository::deleteCompound(id) precisa de alguma forma
// de identificar a linha - mesmo papel de Oil::id. Preenchido por
// GeochemistryRepository::saveCompound() apos o INSERT (mesmo padrao de
// OilRepository::saveOil).
//
// peakNumber/width/startTime/endTime: dados brutos do pico reportados
// pelo instrumento (FID/MS) - guardados mesmo sem uso imediato nos
// calculos atuais (Planejamento.md, Fase 5).
struct CompoundMeasurement
{
    int id = -1;
    int oilId = -1;
    QString compoundName;
    QString category;
    QString source;
    double area = 0.0;
    std::optional<double> retentionTime;
    std::optional<int> peakNumber;
    std::optional<double> width;
    std::optional<double> startTime;
    std::optional<double> endTime;
};

#endif // COMPOUNDMEASUREMENT_H
