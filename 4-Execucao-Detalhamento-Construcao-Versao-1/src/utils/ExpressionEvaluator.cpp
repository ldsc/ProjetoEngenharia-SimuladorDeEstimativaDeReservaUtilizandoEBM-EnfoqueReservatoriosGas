#include "ExpressionEvaluator.h"

#include <cmath>

namespace {
// Parser recursivo-descendente simples: expr := term (('+'|'-') term)*;
// term := factor (('*'|'/') factor)*; factor := ('+'|'-')? primary;
// primary := NUMBER | '(' expr ')'.
struct Parser
{
    QString text;
    int pos = 0;
    bool failed = false;

    void skipSpaces()
    {
        while (pos < text.size() && text.at(pos).isSpace())
            ++pos;
    }

    double parseExpr()
    {
        double value = parseTerm();
        skipSpaces();
        while (pos < text.size() && (text.at(pos) == QLatin1Char('+') || text.at(pos) == QLatin1Char('-'))) {
            const QChar op = text.at(pos++);
            const double rhs = parseTerm();
            value = (op == QLatin1Char('+')) ? value + rhs : value - rhs;
            skipSpaces();
        }
        return value;
    }

    double parseTerm()
    {
        double value = parseFactor();
        skipSpaces();
        while (pos < text.size() && (text.at(pos) == QLatin1Char('*') || text.at(pos) == QLatin1Char('/'))) {
            const QChar op = text.at(pos++);
            const double rhs = parseFactor();
            value = (op == QLatin1Char('*')) ? value * rhs : value / rhs;
            skipSpaces();
        }
        return value;
    }

    double parseFactor()
    {
        skipSpaces();
        if (pos < text.size() && (text.at(pos) == QLatin1Char('+') || text.at(pos) == QLatin1Char('-'))) {
            const bool negative = text.at(pos) == QLatin1Char('-');
            ++pos;
            const double value = parseFactor();
            return negative ? -value : value;
        }
        return parsePrimary();
    }

    double parsePrimary()
    {
        skipSpaces();
        if (pos < text.size() && text.at(pos) == QLatin1Char('(')) {
            ++pos;
            const double value = parseExpr();
            skipSpaces();
            if (pos < text.size() && text.at(pos) == QLatin1Char(')'))
                ++pos;
            else
                failed = true;
            return value;
        }
        return parseNumber();
    }

    double parseNumber()
    {
        skipSpaces();
        const int start = pos;
        while (pos < text.size() && (text.at(pos).isDigit() || text.at(pos) == QLatin1Char('.')))
            ++pos;
        if (pos == start) {
            failed = true;
            return 0.0;
        }
        bool ok = false;
        const double value = text.mid(start, pos - start).toDouble(&ok);
        if (!ok)
            failed = true;
        return value;
    }
};
}

double ExpressionEvaluator::evaluate(const QString &expression, bool &ok)
{
    Parser parser;
    parser.text = expression;

    const double value = parser.parseExpr();
    parser.skipSpaces();

    ok = !parser.failed && parser.pos == parser.text.size() && std::isfinite(value);
    return ok ? value : 0.0;
}
