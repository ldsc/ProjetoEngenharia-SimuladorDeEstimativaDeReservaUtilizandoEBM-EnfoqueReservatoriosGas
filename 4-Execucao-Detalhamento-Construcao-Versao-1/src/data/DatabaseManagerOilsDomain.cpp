#include "DatabaseManager.h"

#include "Oil.h"

#include <QDebug>
#include <QSqlError>
#include <QSqlQuery>
#include <QStringList>
#include <QVariant>

// Dominio de type/status na tabela oils (schema v4, achado C2 da auditoria)
// - separado de DatabaseManager.cpp/DatabaseManagerMigration.cpp, que ja
// passavam do limite de ~150 linhas, mesmo padrao OilService/OilServiceQuery.

namespace {
// 'Natural', 'Derramado' - literal SQL a partir de uma lista de Oil. Aspas
// simples dobradas por garantia; as listas sao constantes do codigo, nunca
// entrada do usuario.
QString sqlInList(const QStringList &values)
{
    QStringList quoted;
    for (const QString &value : values)
        quoted << QStringLiteral("'%1'").arg(QString(value).replace(QLatin1Char('\''), QStringLiteral("''")));
    return quoted.join(QStringLiteral(", "));
}

bool execOrFail(QSqlQuery &query, const QString &sql, QString *stepError)
{
    if (query.exec(sql))
        return true;
    if (stepError)
        *stepError = query.lastError().text();
    return false;
}

// Quantas amostras fora do dominio a mensagem de erro lista por extenso.
const int kMaxInvalidListed = 10;
}

QString DatabaseManager::oilsTableSql(const QString &tableName)
{
    // Campos fisicos opcionais (discovery_year, depth, api_gravity) ficam
    // sem NOT NULL de proposito - permitem NULL quando a amostra nao tem
    // essa informacao (Oil::depth/apiGravity sao optional<double> no C++).
    // fid_image/ms_image sao BLOB, nunca caminho de arquivo (convencoes do projeto).
    // CHECK nomeado, pra mensagem do SQLite dizer qual campo falhou
    // ("CHECK constraint failed: oils_status_domain"). IN do SQLite compara
    // com caixa (colacao BINARY) - "fresco" nao passa, igual Oil::isValid().
    return QStringLiteral(
        "CREATE TABLE IF NOT EXISTS %1 ("
        "    id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "    name TEXT NOT NULL,"
        "    country TEXT,"
        "    basin TEXT,"
        "    formation TEXT,"
        "    type TEXT NOT NULL,"
        "    status TEXT NOT NULL,"
        "    discovery_year INTEGER,"
        "    depth REAL,"
        "    api_gravity REAL,"
        "    latitude REAL,"
        "    longitude REAL,"
        "    fid_image BLOB,"
        "    ms_image BLOB,"
        "    created_at TEXT,"
        "    CONSTRAINT oils_type_domain CHECK (type IN (%2)),"
        "    CONSTRAINT oils_status_domain CHECK (status IN (%3))"
        ");")
        .arg(tableName, sqlInList(Oil::validTypes()), sqlInList(Oil::validStatuses()));
}

// 3 -> 4: SQLite nao aceita ALTER TABLE ADD CONSTRAINT, entao segue o
// procedimento de reconstrucao da documentacao do SQLite: tabela nova com
// o CHECK, copia, DROP da antiga, RENAME da nova. Roda com foreign_keys
// OFF (migrateIfNeeded()) - senao o DROP dispararia o ON DELETE CASCADE e
// apagaria os filhos de todas as amostras - e migrateIfNeeded() confere
// foreign_key_check antes do commit.
bool DatabaseManager::migrateV3ToV4(QSqlDatabase &database, QString *stepError)
{
    QSqlQuery fkState(database);
    if (!fkState.exec(QStringLiteral("PRAGMA foreign_keys;")) || !fkState.next()
        || fkState.value(0).toInt() != 0) {
        if (stepError)
            *stepError = QStringLiteral("foreign_keys precisa estar OFF para reconstruir oils.");
        return false;
    }
    fkState.finish();

    // Sem fallback automatico: amostra fora do dominio recusa a migracao
    // inteira (banco intocado, transacao revertida) e diz quais sao - o
    // valor substituto e' decisao de quem conhece o dado, nao do programa.
    QSqlQuery scan(database);
    if (!execOrFail(scan, QStringLiteral("SELECT id, name, type, status FROM oils ORDER BY id;"), stepError))
        return false;
    QStringList invalid;
    int invalidCount = 0;
    while (scan.next()) {
        QString type = scan.value(2).toString();
        if (type == QLatin1String("Natural"))  // nome antigo (ate o schema v5)
            type = QStringLiteral("Óleo cru");
        const QString status = scan.value(3).toString();
        if (Oil::isValidType(type) && Oil::isValidStatus(status))
            continue;
        if (++invalidCount <= kMaxInvalidListed)
            invalid << QStringLiteral("#%1 \"%2\" (tipo \"%3\", status \"%4\")")
                           .arg(scan.value(0).toInt()).arg(scan.value(1).toString(), type, status);
    }
    // DROP TABLE falha com "database table is locked" enquanto houver
    // SELECT ainda ativo na mesma conexao - finish() libera o statement.
    scan.finish();
    if (invalidCount > 0) {
        if (invalidCount > kMaxInvalidListed)
            invalid << QStringLiteral("... e mais %1").arg(invalidCount - kMaxInvalidListed);
        if (stepError)
            *stepError = QStringLiteral(
                "%1 amostra(s) com tipo/status fora do dominio (tipo: %2; status: %3) - nenhum "
                "valor substituto e' escolhido automaticamente. Corrija antes de abrir este banco "
                "nesta versao: %4")
                .arg(invalidCount)
                .arg(Oil::validTypes().join(QStringLiteral(", ")),
                    Oil::validStatuses().join(QStringLiteral(", ")),
                    invalid.join(QStringLiteral("; ")));
        return false;
    }

    // Maior id ja emitido por AUTOINCREMENT: o DROP apaga a linha de oils em
    // sqlite_sequence, e sem restaurar um id de amostra excluida podia ser
    // reaproveitado.
    QSqlQuery seq(database);
    if (!execOrFail(seq, QStringLiteral("SELECT seq FROM sqlite_sequence WHERE name = 'oils';"), stepError))
        return false;
    const qint64 previousSeq = seq.next() ? seq.value(0).toLongLong() : 0;
    seq.finish();

    static const QString kColumns = QStringLiteral(
        "id, name, country, basin, formation, type, status, discovery_year, depth, "
        "api_gravity, latitude, longitude, fid_image, ms_image, created_at");

    // "Natural" (ate o v5) vira "Oleo cru" na copia.
    static const QString kSelect = QString(kColumns).replace(QStringLiteral(" type,"),
        QStringLiteral(" CASE WHEN type = 'Natural' THEN 'Óleo cru' ELSE type END,"));

    QSqlQuery rebuild(database);
    if (!execOrFail(rebuild, oilsTableSql(QStringLiteral("oils_v4")), stepError)
        || !execOrFail(rebuild, QStringLiteral("INSERT INTO oils_v4 (%1) SELECT %2 FROM oils;").arg(kColumns, kSelect), stepError)
        || !execOrFail(rebuild, QStringLiteral("DROP TABLE oils;"), stepError)
        || !execOrFail(rebuild, QStringLiteral("ALTER TABLE oils_v4 RENAME TO oils;"), stepError)
        || !execOrFail(rebuild, QStringLiteral("DELETE FROM sqlite_sequence WHERE name = 'oils';"), stepError))
        return false;

    QSqlQuery restoreSeq(database);
    restoreSeq.prepare(QStringLiteral(
        "INSERT INTO sqlite_sequence (name, seq) "
        "VALUES ('oils', MAX(:previous, (SELECT IFNULL(MAX(id), 0) FROM oils)));"));
    restoreSeq.bindValue(QStringLiteral(":previous"), previousSeq);
    if (!restoreSeq.exec()) {
        if (stepError)
            *stepError = restoreSeq.lastError().text();
        return false;
    }

    // Usada nos passos 3->4 e 4->5 (tipos novos): o log diz so o que fez.
    qInfo() << "DatabaseManager: oils reconstruida com CHECK de dominio em type/status.";
    return true;
}
