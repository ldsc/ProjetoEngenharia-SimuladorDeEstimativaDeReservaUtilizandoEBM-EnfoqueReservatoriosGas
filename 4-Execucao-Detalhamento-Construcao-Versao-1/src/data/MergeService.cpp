#include "MergeService.h"

#include "DatabaseManager.h"

#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QUuid>

QVector<MergeOilPreview> MergeService::previewOils(const QString &caminhoExterno)
{
    QVector<MergeOilPreview> result;
    const QString connectionName = QStringLiteral("merge_preview_") + QUuid::createUuid().toString(QUuid::WithoutBraces);

    {
        QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), connectionName);
        db.setDatabaseName(caminhoExterno);
        // Somente leitura de verdade, garantido pelo driver - previewOils()
        // nunca deve alterar o arquivo externo, nem por acidente.
        db.setConnectOptions(QStringLiteral("QSQLITE_OPEN_READONLY"));
        if (!db.open()) {
            m_lastError = db.lastError().text();
            QSqlDatabase::removeDatabase(connectionName);
            return result;
        }

        // Conexao somente-leitura - nunca pode escrever PRAGMA user_version
        // nem rodar migracao, so recusar se for de uma versao futura que
        // este programa nao entende (ver DatabaseManager::
        // checkSchemaVersionReadOnly()).
        if (!DatabaseManager::checkSchemaVersionReadOnly(db, &m_lastError)) {
            db.close();
            QSqlDatabase::removeDatabase(connectionName);
            return result;
        }

        QSqlQuery query(db);
        if (!query.exec(QStringLiteral(
                "SELECT id, name, country, basin, formation, type, status FROM oils ORDER BY id;"))) {
            m_lastError = query.lastError().text();
            db.close();
            QSqlDatabase::removeDatabase(connectionName);
            return result;
        }

        while (query.next()) {
            MergeOilPreview preview;
            preview.id = query.value(0).toInt();
            preview.name = query.value(1).toString();
            preview.country = query.value(2).toString();
            preview.basin = query.value(3).toString();
            preview.formation = query.value(4).toString();
            preview.type = query.value(5).toString();
            preview.status = query.value(6).toString();
            result.append(preview);
        }
        db.close();
        m_lastError.clear();
    }
    QSqlDatabase::removeDatabase(connectionName);
    return result;
}

QString MergeService::uniqueName(QSqlDatabase &target, const QString &desiredName)
{
    QSqlQuery query(target);
    query.prepare(QStringLiteral("SELECT COUNT(*) FROM oils WHERE name = ?;"));

    auto exists = [&query](const QString &candidate) {
        query.bindValue(0, candidate);
        query.exec();
        query.next();
        return query.value(0).toInt() > 0;
    };

    if (!exists(desiredName))
        return desiredName;

    int suffix = 2;
    QString candidate;
    do {
        candidate = desiredName + QStringLiteral(" (%1)").arg(suffix);
        ++suffix;
    } while (exists(candidate));

    return candidate;
}
