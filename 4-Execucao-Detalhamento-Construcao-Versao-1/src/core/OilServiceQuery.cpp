// Consultas de leitura sobre o cache (busca por termo, filtro por
// OilFilter, valores distintos pra popular a interface). Separado de
// OilService.cpp so por tamanho de arquivo (convencoes do projeto: ~150 linhas) -
// mesma classe, so a metade "cache/CRUD" isolada da metade "consulta em
// memoria".
#include "OilService.h"

#include <QHash>
#include <QSet>
#include <algorithm>

namespace {
// Chave de comparacao de pais: sem caixa, sem acento, espacos colapsados.
QString countryKey(const QString &value)
{
    const QString decomposed = value.simplified().normalized(QString::NormalizationForm_D);
    QString key;
    key.reserve(decomposed.size());
    for (const QChar ch : decomposed) {
        if (ch.category() != QChar::Mark_NonSpacing)
            key.append(ch);
    }
    return key.toCaseFolded();
}

// Sinonimos entre idiomas -> grafia canonica (ingles, decisao da revisao de
// usabilidade, set/2026). Lista curta de proposito: so o caso real
// encontrado no banco ("Brasil" x "Brazil"); estender quando aparecer outro.
const QHash<QString, QString> &countryAliases()
{
    static const QHash<QString, QString> kAliases = {
        {QStringLiteral("brasil"), QStringLiteral("Brazil")},
        {QStringLiteral("brazil"), QStringLiteral("Brazil")},
    };
    return kAliases;
}
}

QVector<std::shared_ptr<Oil>> OilService::searchOils(const QString &term)
{
    loadCache();

    const QString needle = term.trimmed();
    if (needle.isEmpty())
        return m_oilsCache;

    QVector<std::shared_ptr<Oil>> results;
    for (const auto &oil : m_oilsCache) {
        if (oil->name().contains(needle, Qt::CaseInsensitive)
            || oil->country().contains(needle, Qt::CaseInsensitive)
            || oil->basin().contains(needle, Qt::CaseInsensitive)
            || oil->formation().contains(needle, Qt::CaseInsensitive)) {
            results.append(oil);
        }
    }
    return results;
}

QVector<std::shared_ptr<Oil>> OilService::getOilsFiltered(const OilFilter &filter)
{
    loadCache();

    if (filter.isEmpty())
        return m_oilsCache;

    QVector<std::shared_ptr<Oil>> results;
    for (const auto &oil : m_oilsCache) {
        if (matchesFilter(*oil, filter))
            results.append(oil);
    }
    return results;
}

bool OilService::matchesFilter(const Oil &oil, const OilFilter &filter) const
{
    if (!filter.country.isEmpty() && oil.country() != filter.country)
        return false;
    if (!filter.type.isEmpty() && oil.type() != filter.type)
        return false;
    if (!filter.status.isEmpty() && oil.status() != filter.status)
        return false;

    // minAPI/maxAPI comparam com apiGravity (optional<double>) - uma
    // amostra sem apiGravity nao pode satisfazer um limite de faixa.
    if (filter.minAPI && (!oil.apiGravity() || *oil.apiGravity() < *filter.minAPI))
        return false;
    if (filter.maxAPI && (!oil.apiGravity() || *oil.apiGravity() > *filter.maxAPI))
        return false;

    // minYear/maxYear comparam com discoveryYear, que e int puro (sempre
    // presente - ver OilRepository/Planejamento.md).
    if (filter.minYear && oil.discoveryYear() < *filter.minYear)
        return false;
    if (filter.maxYear && oil.discoveryYear() > *filter.maxYear)
        return false;

    return true;
}

QVector<QString> OilService::getAvailableCountries()
{
    loadCache();
    return distinctValues(&Oil::country);
}

QString OilService::canonicalCountry(const QString &country)
{
    const QString typed = country.simplified();
    if (typed.isEmpty())
        return typed;

    const QString key = countryKey(typed);
    const auto alias = countryAliases().constFind(key);
    if (alias != countryAliases().constEnd())
        return alias.value();

    loadCache();
    for (const auto &oil : m_oilsCache) {
        if (!oil->country().isEmpty() && countryKey(oil->country()) == key)
            return oil->country();
    }
    return typed;
}

QVector<QString> OilService::getAvailableTypes()
{
    loadCache();
    return distinctValues(&Oil::type);
}

QVector<QString> OilService::getAvailableStatuses()
{
    loadCache();
    return distinctValues(&Oil::status);
}

QVector<QString> OilService::getAvailableBasins()
{
    loadCache();
    return distinctValues(&Oil::basin);
}

QVector<QString> OilService::getAvailableFormations()
{
    loadCache();
    return distinctValues(&Oil::formation);
}

QVector<QString> OilService::distinctValues(QString (Oil::*getter)() const) const
{
    QSet<QString> seen;
    QVector<QString> values;

    for (const auto &oil : m_oilsCache) {
        const QString value = (oil.get()->*getter)();
        if (value.isEmpty() || seen.contains(value))
            continue;
        seen.insert(value);
        values.append(value);
    }

    std::sort(values.begin(), values.end());
    return values;
}
