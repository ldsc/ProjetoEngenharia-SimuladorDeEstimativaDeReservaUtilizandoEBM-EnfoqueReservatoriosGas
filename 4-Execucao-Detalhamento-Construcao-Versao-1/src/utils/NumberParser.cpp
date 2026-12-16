#include "NumberParser.h"

double NumberParser::parseDouble(const QString &raw, bool &ok)
{
    QString normalized = raw.trimmed();
    if (normalized.contains(QLatin1Char(',')) && !normalized.contains(QLatin1Char('.')))
        normalized.replace(QLatin1Char(','), QLatin1Char('.'));
    return normalized.toDouble(&ok);
}
