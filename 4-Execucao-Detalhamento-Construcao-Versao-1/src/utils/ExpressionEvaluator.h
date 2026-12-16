#ifndef EXPRESSIONEVALUATOR_H
#define EXPRESSIONEVALUATOR_H

#include <QString>

// Avaliador de expressoes aritmeticas simples em texto (+, -, *, /,
// parenteses, menos unario) sobre numeros literais - usado por
// GeochemistryService::calculateRatio() depois que os nomes de composto
// ja foram substituidos por suas areas (ver GeochemistryServiceFormula.cpp).
//
// Utilitario generico (nao especifico de geoquimica, por isso mora em
// src/utils/, nao em src/core/) - escolha explicita no lugar de
// QJSEngine pra nao puxar o modulo QtQml so por isso (convencoes do projeto ja e
// cauteloso com dependencias pesadas, ver racional do mapa).
class ExpressionEvaluator
{
public:
    // ok fica false se a expressao for invalida (parenteses desbalanceados,
    // token inesperado, texto sobrando apos o fim da expressao...) ou
    // resultar em divisao por zero (Inf/NaN).
    static double evaluate(const QString &expression, bool &ok);
};

#endif // EXPRESSIONEVALUATOR_H
