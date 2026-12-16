#ifndef NUMBERPARSER_H
#define NUMBERPARSER_H

#include <QString>

// Conversao texto -> numero aceitando virgula decimal brasileira
// ("12450,5") - usado em qualquer campo geoquimico digitado ou colado
// pelo usuario (convencoes do projeto: "Parsing user-entered compound areas must
// handle Brazilian decimal comma"). Compartilhado entre
// GeochemistryService::importCompounds() e GeochemistryTableWidget, pra
// nao duplicar a regra em dois lugares.
class NumberParser
{
public:
    // So troca ',' por '.' quando o texto nao tem ponto - evita confundir
    // com numeros que ja vem no formato invariante (com ponto).
    static double parseDouble(const QString &raw, bool &ok);
};

#endif // NUMBERPARSER_H
