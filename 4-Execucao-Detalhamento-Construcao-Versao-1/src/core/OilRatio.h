#ifndef OILRATIO_H
#define OILRATIO_H

#include <QString>

// Razao diagnostica de uma amostra, definida por uma formula em texto
// livre - nao se limita a uma divisao simples entre dois compostos,
// permitindo notacoes da literatura como "Ts/(Ts + Tm)" (soma no
// denominador). Dicionario de classes: Capitulo 4 da monografia;
// estrutura: uml/classes.puml.
//
// Struct de dados pura (estereotipo <<struct>>) - sem metodos.
//
// id: mesmo racional de CompoundMeasurement::id - nao esta no
// uml/classes.puml, mas GeochemistryRepository::deleteRatio(id) precisa
// dele. Preenchido por GeochemistryRepository::saveRatio() apos o INSERT.
struct OilRatio
{
    int id = -1;
    int oilId = -1;
    QString name;
    QString formula;
    double value = 0.0;
    bool isManual = false;
};

#endif // OILRATIO_H
