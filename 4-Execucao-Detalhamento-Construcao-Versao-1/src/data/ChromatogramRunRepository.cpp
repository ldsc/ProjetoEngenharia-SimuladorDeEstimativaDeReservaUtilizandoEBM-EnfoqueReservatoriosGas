#include "ChromatogramRunRepository.h"

#include "DatabaseManager.h"

#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

namespace {
const QString kColumns = QStringLiteral(
    "id, oil_id, technique, fraction, file_name, source_path, sample_name, operator, acquired_at, method, "
    "instrument, baseline_drift, is_selected, integrated_at, notes, analysis_year");

QVariant dateOrNull(const QDateTime &value)
{
    return value.isValid() ? QVariant(value.toString(Qt::ISODate)) : QVariant();
}
}

bool ChromatogramRunRepository::saveRun(ChromatogramRun &run)
{
    QSqlQuery query(DatabaseManager::instance().getDatabase());
    query.prepare(QStringLiteral(
        "INSERT INTO chromatogram_runs (oil_id, technique, fraction, file_name, source_path, sample_name, "
        "operator, acquired_at, method, instrument, baseline_drift, is_selected, integrated_at, notes, trace, "
        "analysis_year) "
        "VALUES (:oil_id, :technique, :fraction, :file_name, :source_path, :sample_name, :operator, "
        ":acquired_at, :method, :instrument, :drift, :selected, :integrated_at, :notes, :trace, :year) "
        "ON CONFLICT(technique, file_name, acquired_at) DO UPDATE SET oil_id = excluded.oil_id, "
        "fraction = excluded.fraction, source_path = excluded.source_path, sample_name = excluded.sample_name, "
        "operator = excluded.operator, method = excluded.method, instrument = excluded.instrument, "
        "baseline_drift = excluded.baseline_drift, is_selected = excluded.is_selected, "
        "integrated_at = excluded.integrated_at, notes = excluded.notes, trace = excluded.trace, "
        "analysis_year = excluded.analysis_year"));
    query.bindValue(QStringLiteral(":year"), run.analysisYear > 0 ? QVariant(run.analysisYear) : QVariant());
    query.bindValue(QStringLiteral(":oil_id"), run.oilId);
    query.bindValue(QStringLiteral(":technique"), run.technique);
    query.bindValue(QStringLiteral(":fraction"), run.fraction);
    query.bindValue(QStringLiteral(":file_name"), run.fileName);
    query.bindValue(QStringLiteral(":source_path"), run.sourcePath);
    query.bindValue(QStringLiteral(":sample_name"), run.sampleName);
    query.bindValue(QStringLiteral(":operator"), run.operatorName);
    // acquired_at entra no UNIQUE: NULL nunca colide no SQLite, entao sem
    // data vira texto vazio (senao reimportar duplicaria).
    query.bindValue(QStringLiteral(":acquired_at"), run.acquiredAt.isValid()
        ? run.acquiredAt.toString(Qt::ISODate) : QString(QLatin1String("")));
    query.bindValue(QStringLiteral(":method"), run.method);
    query.bindValue(QStringLiteral(":instrument"), run.instrument);
    query.bindValue(QStringLiteral(":drift"), run.baselineDrift ? QVariant(*run.baselineDrift) : QVariant());
    query.bindValue(QStringLiteral(":selected"), run.isSelected ? 1 : 0);
    query.bindValue(QStringLiteral(":integrated_at"), dateOrNull(run.integratedAt));
    query.bindValue(QStringLiteral(":notes"), run.notes);
    query.bindValue(QStringLiteral(":trace"), run.trace.isEmpty() ? QVariant(QMetaType(QMetaType::QByteArray)) : QVariant(run.trace));
    if (!execChecked(query))
        return false;

    QSqlQuery idQuery(DatabaseManager::instance().getDatabase());
    idQuery.prepare(QStringLiteral("SELECT id FROM chromatogram_runs WHERE technique = :t AND file_name = :f "
                                   "AND acquired_at = :a"));
    idQuery.bindValue(QStringLiteral(":t"), run.technique);
    idQuery.bindValue(QStringLiteral(":f"), run.fileName);
    idQuery.bindValue(QStringLiteral(":a"), run.acquiredAt.isValid() ? run.acquiredAt.toString(Qt::ISODate)
                                                                     : QString(QLatin1String("")));
    if (!execChecked(idQuery) || !idQuery.next())
        return false;
    run.id = idQuery.value(0).toInt();
    return true;
}

ChromatogramRun ChromatogramRunRepository::fromQuery(const QSqlQuery &query, bool withTrace)
{
    ChromatogramRun run;
    run.id = query.value(0).toInt();
    run.oilId = query.value(1).toInt();
    run.technique = query.value(2).toString();
    run.fraction = query.value(3).toString();
    run.fileName = query.value(4).toString();
    run.sourcePath = query.value(5).toString();
    run.sampleName = query.value(6).toString();
    run.operatorName = query.value(7).toString();
    run.acquiredAt = QDateTime::fromString(query.value(8).toString(), Qt::ISODate);
    run.method = query.value(9).toString();
    run.instrument = query.value(10).toString();
    if (!query.value(11).isNull())
        run.baselineDrift = query.value(11).toDouble();
    run.isSelected = query.value(12).toInt() != 0;
    run.integratedAt = QDateTime::fromString(query.value(13).toString(), Qt::ISODate);
    run.notes = query.value(14).toString();
    run.analysisYear = query.value(15).toInt();
    if (withTrace)
        run.trace = query.value(16).toByteArray();
    return run;
}

QVector<ChromatogramRun> ChromatogramRunRepository::getRunsByOil(int oilId, bool withTrace)
{
    QSqlQuery query(DatabaseManager::instance().getDatabase());
    query.prepare(QStringLiteral("SELECT %1%2 FROM chromatogram_runs WHERE oil_id = :oil_id "
                                 "ORDER BY acquired_at, technique, fraction")
                      .arg(kColumns, withTrace ? QStringLiteral(", trace") : QString()));
    query.bindValue(QStringLiteral(":oil_id"), oilId);
    QVector<ChromatogramRun> result;
    if (!execChecked(query))
        return result;
    while (query.next())
        result.append(fromQuery(query, withTrace));
    return result;
}

QVector<ChromatogramRun> ChromatogramRunRepository::getAllRuns()
{
    QSqlQuery query(DatabaseManager::instance().getDatabase());
    QVector<ChromatogramRun> result;
    query.prepare(QStringLiteral("SELECT %1 FROM chromatogram_runs ORDER BY acquired_at").arg(kColumns));
    if (!execChecked(query))
        return result;
    while (query.next())
        result.append(fromQuery(query, false));
    return result;
}

bool ChromatogramRunRepository::clearSelection(int oilId, const QString &technique, const QString &fraction)
{
    QSqlQuery query(DatabaseManager::instance().getDatabase());
    query.prepare(QStringLiteral("UPDATE chromatogram_runs SET is_selected = 0, trace = NULL WHERE oil_id = :o "
                                 "AND technique = :t AND IFNULL(fraction, '') = :f"));
    query.bindValue(QStringLiteral(":o"), oilId);
    query.bindValue(QStringLiteral(":t"), technique);
    query.bindValue(QStringLiteral(":f"), fraction);
    return execChecked(query);
}

bool ChromatogramRunRepository::beginBatch()
{
    return DatabaseManager::instance().getDatabase().transaction();
}

bool ChromatogramRunRepository::commitBatch()
{
    return DatabaseManager::instance().getDatabase().commit();
}

void ChromatogramRunRepository::rollbackBatch()
{
    DatabaseManager::instance().getDatabase().rollback();
}

bool ChromatogramRunRepository::execChecked(QSqlQuery &query)
{
    if (!query.exec()) {
        m_lastError = query.lastError().text();
        return false;
    }
    m_lastError.clear();
    return true;
}
