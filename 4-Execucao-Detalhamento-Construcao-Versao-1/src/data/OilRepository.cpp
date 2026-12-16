#include "OilRepository.h"
#include "DatabaseManager.h"

#include <QCoreApplication>
#include <QSqlError>
#include <QSqlQuery>

namespace {
// Lista de colunas fixa (nao vem de entrada do usuario) - so pra nao repetir
// os 15 nomes em cada SELECT. Os valores em si sempre entram/saem via
// bindValue()/query.value(), nunca concatenados na string SQL.
const QString kOilColumns = QStringLiteral(
    "id, name, country, basin, formation, type, status, discovery_year, "
    "depth, api_gravity, latitude, longitude, fid_image, ms_image, created_at");
}

bool OilRepository::saveOil(Oil &oil)
{
    QSqlQuery query(DatabaseManager::instance().getDatabase());
    query.prepare(QStringLiteral(
        "INSERT INTO oils (name, country, basin, formation, type, status, "
        "discovery_year, depth, api_gravity, latitude, longitude, fid_image, "
        "ms_image, created_at) VALUES (:name, :country, :basin, :formation, "
        ":type, :status, :discovery_year, :depth, :api_gravity, :latitude, "
        ":longitude, :fid_image, :ms_image, :created_at)"));
    bindOilFields(query, oil);

    if (!execChecked(query))
        return false;

    oil.setId(query.lastInsertId().toInt());
    return true;
}

bool OilRepository::updateOil(const Oil &oil)
{
    QSqlQuery query(DatabaseManager::instance().getDatabase());
    query.prepare(QStringLiteral(
        "UPDATE oils SET name = :name, country = :country, basin = :basin, "
        "formation = :formation, type = :type, status = :status, "
        "discovery_year = :discovery_year, depth = :depth, "
        "api_gravity = :api_gravity, latitude = :latitude, "
        "longitude = :longitude, fid_image = :fid_image, "
        "ms_image = :ms_image, created_at = :created_at WHERE id = :id"));
    bindOilFields(query, oil);
    query.bindValue(":id", oil.id());

    if (!execChecked(query))
        return false;
    if (query.numRowsAffected() == 0) {
        m_lastError = QCoreApplication::translate("OilRepository",
            "Amostra #%1 nao encontrada para atualizacao.").arg(oil.id());
        return false;
    }
    return true;
}

bool OilRepository::deleteOil(int id)
{
    QSqlQuery query(DatabaseManager::instance().getDatabase());
    query.prepare(QStringLiteral("DELETE FROM oils WHERE id = :id"));
    query.bindValue(":id", id);

    if (!execChecked(query))
        return false;
    if (query.numRowsAffected() == 0) {
        m_lastError = QCoreApplication::translate("OilRepository",
            "Amostra #%1 nao encontrada para remocao.").arg(id);
        return false;
    }
    return true;
}

Oil *OilRepository::getOilById(int id)
{
    QSqlQuery query(DatabaseManager::instance().getDatabase());
    query.prepare(QStringLiteral("SELECT ") + kOilColumns + QStringLiteral(" FROM oils WHERE id = :id"));
    query.bindValue(":id", id);

    // query.next() == false so significa "nao encontrado", nao e erro -
    // m_lastError ja fica limpo por execChecked().
    if (!execChecked(query) || !query.next())
        return nullptr;
    return oilFromQuery(query);
}

QVector<Oil *> OilRepository::getAllOils()
{
    QSqlQuery query(DatabaseManager::instance().getDatabase());
    query.prepare(QStringLiteral("SELECT ") + kOilColumns + QStringLiteral(" FROM oils ORDER BY name"));
    return fetchOils(query);
}

QVector<Oil *> OilRepository::getOilsByCountry(const QString &country)
{
    QSqlQuery query(DatabaseManager::instance().getDatabase());
    query.prepare(QStringLiteral("SELECT ") + kOilColumns
        + QStringLiteral(" FROM oils WHERE country = :country ORDER BY name"));
    query.bindValue(":country", country);
    return fetchOils(query);
}

QVector<Oil *> OilRepository::getOilsByType(const QString &type)
{
    QSqlQuery query(DatabaseManager::instance().getDatabase());
    query.prepare(QStringLiteral("SELECT ") + kOilColumns
        + QStringLiteral(" FROM oils WHERE type = :type ORDER BY name"));
    query.bindValue(":type", type);
    return fetchOils(query);
}

int OilRepository::getTotalCount()
{
    QSqlQuery query(DatabaseManager::instance().getDatabase());
    query.prepare(QStringLiteral("SELECT COUNT(*) FROM oils"));
    return execChecked(query) && query.next() ? query.value(0).toInt() : 0;
}

bool OilRepository::oilExists(int id)
{
    QSqlQuery query(DatabaseManager::instance().getDatabase());
    query.prepare(QStringLiteral("SELECT 1 FROM oils WHERE id = :id LIMIT 1"));
    query.bindValue(":id", id);
    return execChecked(query) && query.next();
}

bool OilRepository::execChecked(QSqlQuery &query)
{
    if (!query.exec()) {
        m_lastError = query.lastError().text();
        return false;
    }
    m_lastError.clear();
    return true;
}

QVector<Oil *> OilRepository::fetchOils(QSqlQuery &query)
{
    QVector<Oil *> oils;
    if (!execChecked(query))
        return oils;

    while (query.next())
        oils.append(oilFromQuery(query));
    return oils;
}
