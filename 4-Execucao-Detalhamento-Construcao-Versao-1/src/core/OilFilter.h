#ifndef OILFILTER_H
#define OILFILTER_H

#include <QString>
#include <optional>

// Representa um conjunto de criterios usados para filtrar amostras de oleo
// armazenadas. Dicionario de classes: Capitulo 4 da monografia.
//
// Struct de dados pura (estereotipo <<struct>> no uml/classes.puml) - campos
// publicos, sem getters/setters, diferente da classe Oil.
//
// Convencao de "sem filtro definido": country/type/status vazios e
// minAPI/maxAPI/minYear/maxYear ausentes (optional<> sem valor) sao o
// neutro de cada criterio - mesma convencao de Oil::depth/Oil::apiGravity,
// mantida aqui para consistencia. isEmpty() confere isso.
struct OilFilter
{
    QString country;
    QString type;
    QString status;
    std::optional<double> minAPI;
    std::optional<double> maxAPI;
    std::optional<int> minYear;
    std::optional<int> maxYear;

    // Verdadeiro quando nenhum criterio foi definido (todos os campos no
    // valor neutro) - a busca correspondente deve retornar todas as
    // amostras, sem clausulas de filtro.
    bool isEmpty() const;
};

#endif // OILFILTER_H
