#include "GeochemistryRepository.h"
#include "DatabaseManager.h"

#include <QCoreApplication>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

namespace {
QVariant optOrNull(const std::optional<double> &value)
{
    return value ? QVariant(*value) : QVariant();
}
}

bool GeochemistryRepository::saveCompound(CompoundMeasurement &measurement)
{
    QSqlQuery query(DatabaseManager::instance().getDatabase());
    query.prepare(QStringLiteral(
        "INSERT INTO compound_measurements (oil_id, compound_name, category, source, area, "
        "retention_time, peak_number, width, start_time, end_time) VALUES (:oil_id, "
        ":compound_name, :category, :source, :area, :retention_time, :peak_number, :width, "
        ":start_time, :end_time)"));
    query.bindValue(QStringLiteral(":oil_id"), measurement.oilId);
    query.bindValue(QStringLiteral(":compound_name"), measurement.compoundName);
    query.bindValue(QStringLiteral(":category"), measurement.category.isEmpty() ? QVariant() : QVariant(measurement.category));
    query.bindValue(QStringLiteral(":source"), measurement.source);
    query.bindValue(QStringLiteral(":area"), measurement.area);
    query.bindValue(QStringLiteral(":retention_time"), optOrNull(measurement.retentionTime));
    query.bindValue(QStringLiteral(":peak_number"), measurement.peakNumber ? QVariant(*measurement.peakNumber) : QVariant());
    query.bindValue(QStringLiteral(":width"), optOrNull(measurement.width));
    query.bindValue(QStringLiteral(":start_time"), optOrNull(measurement.startTime));
    query.bindValue(QStringLiteral(":end_time"), optOrNull(measurement.endTime));

    if (!execChecked(query))
        return false;

    measurement.id = query.lastInsertId().toInt();
    return true;
}

QVector<CompoundMeasurement> GeochemistryRepository::getCompoundsByOil(int oilId)
{
    QSqlQuery query(DatabaseManager::instance().getDatabase());
    query.prepare(QStringLiteral(
        "SELECT id, oil_id, compound_name, category, source, area, retention_time, "
        "peak_number, width, start_time, end_time FROM compound_measurements "
        "WHERE oil_id = :oil_id ORDER BY id"));
    query.bindValue(QStringLiteral(":oil_id"), oilId);

    QVector<CompoundMeasurement> result;
    if (!execChecked(query))
        return result;

    while (query.next()) {
        CompoundMeasurement measurement;
        measurement.id = query.value(0).toInt();
        measurement.oilId = query.value(1).toInt();
        measurement.compoundName = query.value(2).toString();
        measurement.category = query.value(3).toString();
        measurement.source = query.value(4).toString();
        measurement.area = query.value(5).toDouble();

        const QVariant retentionTime = query.value(6);
        measurement.retentionTime = retentionTime.isNull() ? std::nullopt : std::optional<double>(retentionTime.toDouble());
        const QVariant peakNumber = query.value(7);
        measurement.peakNumber = peakNumber.isNull() ? std::nullopt : std::optional<int>(peakNumber.toInt());
        const QVariant width = query.value(8);
        measurement.width = width.isNull() ? std::nullopt : std::optional<double>(width.toDouble());
        const QVariant startTime = query.value(9);
        measurement.startTime = startTime.isNull() ? std::nullopt : std::optional<double>(startTime.toDouble());
        const QVariant endTime = query.value(10);
        measurement.endTime = endTime.isNull() ? std::nullopt : std::optional<double>(endTime.toDouble());

        result.append(measurement);
    }
    return result;
}

bool GeochemistryRepository::deleteCompound(int id)
{
    QSqlQuery query(DatabaseManager::instance().getDatabase());
    query.prepare(QStringLiteral("DELETE FROM compound_measurements WHERE id = :id"));
    query.bindValue(QStringLiteral(":id"), id);

    if (!execChecked(query))
        return false;
    if (query.numRowsAffected() == 0) {
        m_lastError = QCoreApplication::translate("GeochemistryRepository",
            "Composto #%1 não encontrado para remoção.").arg(id);
        return false;
    }
    return true;
}

bool GeochemistryRepository::updateCompoundArea(int id, double area)
{
    QSqlQuery query(DatabaseManager::instance().getDatabase());
    query.prepare(QStringLiteral("UPDATE compound_measurements SET area = :area WHERE id = :id"));
    query.bindValue(QStringLiteral(":area"), area);
    query.bindValue(QStringLiteral(":id"), id);
    return execChecked(query);
}

bool GeochemistryRepository::deleteCompoundsByCategory(int oilId, const QString &source,
    const QStringList &categories)
{
    for (const QString &category : categories) {
        QSqlQuery query(DatabaseManager::instance().getDatabase());
        query.prepare(QStringLiteral("DELETE FROM compound_measurements WHERE oil_id = :oil_id AND source = :source "
                                     "AND category = :category"));
        query.bindValue(QStringLiteral(":oil_id"), oilId);
        query.bindValue(QStringLiteral(":source"), source);
        query.bindValue(QStringLiteral(":category"), category);
        if (!execChecked(query))
            return false;
    }
    return true;
}

bool GeochemistryRepository::execChecked(QSqlQuery &query)
{
    if (!query.exec()) {
        m_lastError = query.lastError().text();
        return false;
    }
    m_lastError.clear();
    return true;
}
