#include "MergeService.h"

#include "DatabaseManager.h"
#include "Oil.h"

#include <QCoreApplication>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QUuid>

namespace {

// Copia os registros filhos de uma tabela (compound_measurements/
// oil_ratios/oil_classifications) de oldOilId (no source) pra newOilId
// (no target) - mesmo padrao pras tres: SELECT no source, INSERT no
// target, um por um. selectSql/insertSql precisam ter as colunas na
// MESMA ordem (sem contar oil_id, que e sempre o 1o bind do insert).
bool copyChildRows(QSqlDatabase &source, QSqlDatabase &target, int oldOilId, int newOilId,
    const QString &selectSql, const QString &insertSql, int columnCount, QString *error)
{
    QSqlQuery select(source);
    select.prepare(selectSql);
    select.bindValue(0, oldOilId);
    if (!select.exec()) {
        *error = select.lastError().text();
        return false;
    }

    QSqlQuery insert(target);
    insert.prepare(insertSql);

    while (select.next()) {
        insert.bindValue(0, newOilId);
        for (int i = 0; i < columnCount; ++i)
            insert.bindValue(i + 1, select.value(i));
        if (!insert.exec()) {
            *error = insert.lastError().text();
            return false;
        }
    }
    return true;
}

bool copyCompoundMeasurements(QSqlDatabase &source, QSqlDatabase &target, int oldOilId, int newOilId, QString *error)
{
    return copyChildRows(source, target, oldOilId, newOilId,
        QStringLiteral(
            "SELECT compound_name, category, source, area, retention_time, peak_number, width, start_time, "
            "end_time FROM compound_measurements WHERE oil_id = ?;"),
        QStringLiteral(
            "INSERT INTO compound_measurements "
            "(oil_id, compound_name, category, source, area, retention_time, peak_number, width, start_time, "
            "end_time) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?);"),
        9, error);
}

bool copyOilRatios(QSqlDatabase &source, QSqlDatabase &target, int oldOilId, int newOilId, QString *error)
{
    return copyChildRows(source, target, oldOilId, newOilId,
        QStringLiteral("SELECT name, formula, value, is_manual FROM oil_ratios WHERE oil_id = ? ORDER BY id;"),
        // ON CONFLICT obrigatorio desde o schema v2 (indice UNIQUE em
        // oil_id/formula, achado C3): um .db de origem anterior a correcao
        // ainda tem razoes duplicadas, e sem isto a segunda copia violaria
        // o indice e abortaria o merge inteiro. Com o ORDER BY id acima, a
        // ultima copiada vence - mesmo criterio "id mais alto" da dedupe
        // feita pela migracao.
        QStringLiteral("INSERT INTO oil_ratios (oil_id, name, formula, value, is_manual) "
                       "VALUES (?, ?, ?, ?, ?) "
                       "ON CONFLICT(oil_id, formula) DO UPDATE SET "
                       "    name = excluded.name, "
                       "    value = excluded.value, "
                       "    is_manual = excluded.is_manual;"),
        4, error);
}

bool copyClassification(QSqlDatabase &source, QSqlDatabase &target, int oldOilId, int newOilId, QString *error)
{
    // oil_id e UNIQUE em oil_classifications - no maximo uma linha por
    // amostra, entao nao reaproveita copyChildRows() (que assume
    // zero-ou-mais); ausencia de classificacao nao e erro.
    return copyChildRows(source, target, oldOilId, newOilId,
        QStringLiteral("SELECT category, notes, classified_at FROM oil_classifications WHERE oil_id = ?;"),
        QStringLiteral("INSERT INTO oil_classifications (oil_id, category, notes, classified_at) VALUES (?, ?, ?, ?);"),
        3, error);
}

// Injecoes registradas e fotos (schema v5). O banco externo pode ser de uma
// versao anterior, sem essas tabelas - ai nao ha o que copiar. Injecao que
// o banco local ja tem (mesmo arquivo/data/tecnica, indice UNIQUE) fica
// como esta: INSERT OR IGNORE.
bool sourceHasTable(QSqlDatabase &source, const QString &table)
{
    QSqlQuery query(source);
    query.prepare(QStringLiteral("SELECT name FROM sqlite_master WHERE type = 'table' AND name = ?;"));
    query.bindValue(0, table);
    return query.exec() && query.next();
}

bool copyRunsAndPhotos(QSqlDatabase &source, QSqlDatabase &target, int oldOilId, int newOilId, QString *error)
{
    if (sourceHasTable(source, QStringLiteral("chromatogram_runs"))
        && !copyChildRows(source, target, oldOilId, newOilId,
            QStringLiteral("SELECT technique, fraction, file_name, source_path, sample_name, operator, acquired_at, "
                           "analysis_year, method, instrument, baseline_drift, is_selected, integrated_at, notes, trace "
                           "FROM chromatogram_runs WHERE oil_id = ?;"),
            QStringLiteral("INSERT OR IGNORE INTO chromatogram_runs (oil_id, technique, fraction, file_name, source_path, "
                           "sample_name, operator, acquired_at, analysis_year, method, instrument, baseline_drift, "
                           "is_selected, integrated_at, notes, trace) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?);"),
            15, error))
        return false;
    if (sourceHasTable(source, QStringLiteral("oil_photos"))
        && !copyChildRows(source, target, oldOilId, newOilId,
            QStringLiteral("SELECT image, caption, created_at FROM oil_photos WHERE oil_id = ?;"),
            QStringLiteral("INSERT INTO oil_photos (oil_id, image, caption, created_at) VALUES (?, ?, ?, ?);"), 3, error))
        return false;
    return true;
}

// Achado C2 da auditoria: type/status eram copiados verbatim do banco de
// origem - outro laboratorio, com convencao propria, entrava sem aviso.
// Confere TODAS as amostras escolhidas antes de copiar qualquer uma: uma
// fora do dominio (Oil::validTypes()/validStatuses()) recusa a mesclagem
// inteira, sem copia parcial e sem valor substituto. O CHECK de oils
// (schema v4) ja barraria o INSERT, mas so na primeira e com erro de SQL
// cru - aqui o usuario ve quais amostras e quais valores. Id que nao existe
// no externo passa daqui e continua sendo erro do laco de copia.
bool validateOilDomain(QSqlDatabase &source, const QList<int> &ids, QString *error)
{
    QSqlQuery select(source);
    select.prepare(QStringLiteral("SELECT name, type, status FROM oils WHERE id = ?;"));

    QStringList invalid;
    for (int id : ids) {
        select.bindValue(0, id);
        if (!select.exec()) {
            *error = select.lastError().text();
            return false;
        }
        if (!select.next())
            continue;
        QString type = select.value(1).toString();
        if (type == QLatin1String("Natural"))  // nome antigo (banco ate o schema v5)
            type = QStringLiteral("Óleo cru");
        const QString status = select.value(2).toString();
        if (!Oil::isValidType(type) || !Oil::isValidStatus(status))
            invalid << QStringLiteral("\"%1\" (tipo \"%2\", status \"%3\")")
                           .arg(select.value(0).toString(), type, status);
    }

    if (invalid.isEmpty())
        return true;

    *error = QCoreApplication::translate("MergeService",
        "Mesclagem recusada: %1 amostra(s) do banco externo com tipo ou status fora dos valores "
        "válidos (tipo: %2; status: %3). Nada foi copiado.\n\n%4")
        .arg(invalid.size())
        .arg(Oil::validTypes().join(QStringLiteral(", ")),
            Oil::validStatuses().join(QStringLiteral(", ")),
            invalid.join(QStringLiteral("\n")));
    return false;
}

}

MergeResult MergeService::mergeOils(const QString &caminhoExterno, const QList<int> &idsEscolhidos)
{
    MergeResult result;
    const QString connectionName = QStringLiteral("merge_source_") + QUuid::createUuid().toString(QUuid::WithoutBraces);

    bool ok = false;
    QString error;

    // source (QSqlDatabase) precisa ser destruida ANTES de
    // QSqlDatabase::removeDatabase() la embaixo - por isso o escopo
    // extra (mesmo padrao de DatabaseProfileManager/previewOils()).
    // Chamar removeDatabase() com a QSqlDatabase ainda viva gera o aviso
    // "connection is still in use" do Qt, mesmo sem query pendente.
    {
        QSqlDatabase source = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), connectionName);
        source.setDatabaseName(caminhoExterno);
        source.setConnectOptions(QStringLiteral("QSQLITE_OPEN_READONLY"));
        if (!source.open()) {
            m_lastError = source.lastError().text();
            QSqlDatabase::removeDatabase(connectionName);
            return result;
        }

        // Mesma checagem somente-leitura de previewOils() - recusa antes
        // de ler qualquer oleo se o banco externo for de uma versao
        // futura que este programa nao entende.
        if (!DatabaseManager::checkSchemaVersionReadOnly(source, &m_lastError)) {
            source.close();
            QSqlDatabase::removeDatabase(connectionName);
            return result;
        }

        if (!validateOilDomain(source, idsEscolhidos, &m_lastError)) {
            source.close();
            QSqlDatabase::removeDatabase(connectionName);
            return result;
        }

        // Conexao singleton do processo - "banco atual" e' sempre esta,
        // nao uma conexao independente (diferente do source, que e'
        // sempre secundaria e descartavel).
        QSqlDatabase target = DatabaseManager::instance().getDatabase();

        ok = target.transaction();
        if (!ok) {
            error = target.lastError().text();
        } else {
            for (int externalId : idsEscolhidos) {
                QSqlQuery selectOil(source);
                selectOil.prepare(QStringLiteral(
                    "SELECT name, country, basin, formation, type, status, discovery_year, depth, "
                    "api_gravity, latitude, longitude, fid_image, ms_image, created_at FROM oils WHERE id = ?;"));
                selectOil.bindValue(0, externalId);
                if (!selectOil.exec() || !selectOil.next()) {
                    error = QStringLiteral("Amostra id %1 não encontrada no banco externo.").arg(externalId);
                    ok = false;
                    break;
                }

                const QString originalName = selectOil.value(0).toString();
                const QString finalName = uniqueName(target, originalName);

                QSqlQuery insertOil(target);
                insertOil.prepare(QStringLiteral(
                    "INSERT INTO oils (name, country, basin, formation, type, status, discovery_year, depth, "
                    "api_gravity, latitude, longitude, fid_image, ms_image, created_at) "
                    "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?);"));
                insertOil.bindValue(0, finalName);
                for (int i = 1; i <= 13; ++i)
                    insertOil.bindValue(i, selectOil.value(i)); // 1..13 = country..created_at, mesma ordem do SELECT
                if (selectOil.value(4).toString() == QLatin1String("Natural"))  // coluna 4 = type
                    insertOil.bindValue(4, QStringLiteral("Óleo cru"));

                if (!insertOil.exec()) {
                    error = insertOil.lastError().text();
                    ok = false;
                    break;
                }

                const int newOilId = insertOil.lastInsertId().toInt();

                if (!copyCompoundMeasurements(source, target, externalId, newOilId, &error)
                    || !copyOilRatios(source, target, externalId, newOilId, &error)
                    || !copyRunsAndPhotos(source, target, externalId, newOilId, &error)
                    || !copyClassification(source, target, externalId, newOilId, &error)) {
                    ok = false;
                    break;
                }

                result.mergedCount++;
                if (finalName != originalName)
                    result.renamed.insert(originalName, finalName);
            }

            if (ok) {
                ok = target.commit();
                if (!ok)
                    error = target.lastError().text();
            }
            if (!ok)
                target.rollback();
        }

        source.close();
    }
    QSqlDatabase::removeDatabase(connectionName);

    if (!ok) {
        m_lastError = error;
        result = MergeResult();
    } else {
        m_lastError.clear();
    }

    return result;
}
