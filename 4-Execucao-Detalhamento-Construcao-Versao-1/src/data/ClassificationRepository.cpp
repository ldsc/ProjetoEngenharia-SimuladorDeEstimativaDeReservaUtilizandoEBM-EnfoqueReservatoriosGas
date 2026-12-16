#include "ClassificationRepository.h"
#include "DatabaseManager.h"

#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

bool ClassificationRepository::saveClassification(int oilId, const QString &category,
    const QString &notes, const QDateTime &classifiedAt)
{
    QSqlQuery query(DatabaseManager::instance().getDatabase());
    query.prepare(QStringLiteral(
        "INSERT INTO oil_classifications (oil_id, category, notes, classified_at) "
        "VALUES (:oil_id, :category, :notes, :classified_at) "
        "ON CONFLICT(oil_id) DO UPDATE SET "
        "    category = excluded.category, "
        "    notes = excluded.notes, "
        "    classified_at = excluded.classified_at"));
    query.bindValue(QStringLiteral(":oil_id"), oilId);
    query.bindValue(QStringLiteral(":category"), category);
    query.bindValue(QStringLiteral(":notes"), notes.isEmpty() ? QVariant() : QVariant(notes));
    query.bindValue(QStringLiteral(":classified_at"), classifiedAt.toString(Qt::ISODate));

    if (!query.exec()) {
        m_lastError = query.lastError().text();
        return false;
    }

    m_lastError.clear();
    return true;
}

ClassificationResult ClassificationRepository::getClassification(int oilId)
{
    QSqlQuery query(DatabaseManager::instance().getDatabase());
    query.prepare(QStringLiteral(
        "SELECT category, notes, classified_at FROM oil_classifications WHERE oil_id = :oil_id"));
    query.bindValue(QStringLiteral(":oil_id"), oilId);

    ClassificationResult result;

    if (!query.exec()) {
        m_lastError = query.lastError().text();
        return result;
    }
    if (!query.next()) {
        // Nao encontrada nao e erro - so significa "ainda nao classificada".
        m_lastError.clear();
        return result;
    }

    result.category = query.value(0).toString();
    result.notes = query.value(1).toString();
    result.classifiedAt = QDateTime::fromString(query.value(2).toString(), Qt::ISODate);

    m_lastError.clear();
    return result;
}
