#include "DatabaseManager.h"
#include "DatabaseBackup.h"

#include <QDebug>
#include <QSqlError>
#include <QSqlQuery>

// Migracao de schema versionada (Fase 7 - Planejamento.md) - separado de
// DatabaseManager.cpp (que ja estava proximo do limite de ~150 linhas)
// seguindo o mesmo padrao de outras classes do projeto (OilService/
// OilServiceQuery, ExportService/ExportServiceMapping etc.).

namespace {
// Desliga foreign_keys enquanto os passos rodam e restaura o estado de
// antes ao sair (sucesso ou falha). Necessario desde o passo 3->4, que
// reconstroi oils: com foreign_keys ON, DROP TABLE oils faz um DELETE
// implicito e o ON DELETE CASCADE apagaria compostos, razoes e
// classificacoes de TODAS as amostras. O PRAGMA e' ignorado dentro de
// transacao, por isso fica em volta do laco, nao dentro do passo.
class ForeignKeysOffGuard
{
public:
    explicit ForeignKeysOffGuard(QSqlDatabase &database)
        : m_database(database)
    {
        QSqlQuery state(m_database);
        m_wasOn = state.exec(QStringLiteral("PRAGMA foreign_keys;")) && state.next()
            && state.value(0).toInt() == 1;
        if (m_wasOn)
            QSqlQuery(m_database).exec(QStringLiteral("PRAGMA foreign_keys = OFF;"));
    }

    ~ForeignKeysOffGuard()
    {
        if (m_wasOn)
            QSqlQuery(m_database).exec(QStringLiteral("PRAGMA foreign_keys = ON;"));
    }

private:
    QSqlDatabase &m_database;
    bool m_wasOn = false;
};
}

bool DatabaseManager::migrateIfNeeded(QSqlDatabase &database, QString *errorMessage)
{
    QSqlQuery versionQuery(database);
    if (!versionQuery.exec(QStringLiteral("PRAGMA user_version;")) || !versionQuery.next()) {
        const QString msg = QStringLiteral("Falha ao ler a versao do schema (PRAGMA user_version).");
        if (errorMessage)
            *errorMessage = msg;
        qWarning() << "DatabaseManager:" << msg;
        return false;
    }
    int version = versionQuery.value(0).toInt();
    // Statement pendente na conexao impede DROP TABLE ("database table is
    // locked") - o passo 3->4 reconstroi oils, entao nada fica ativo aqui.
    versionQuery.finish();

    if (version > kCurrentSchemaVersion) {
        const QString msg = QStringLiteral(
            "Este banco de dados foi criado por uma versao mais nova do GeoForense "
            "(schema versao %1, esta versao do programa entende ate a versao %2). "
            "Atualize o programa antes de abrir este banco.")
            .arg(version).arg(kCurrentSchemaVersion);
        if (errorMessage)
            *errorMessage = msg;
        qWarning() << "DatabaseManager:" << msg;
        return false;
    }

    if (version == kCurrentSchemaVersion)
        return true;

    if (version == 0) {
        // Ambiguo de proposito: PRAGMA user_version comeca em 0 tanto num
        // arquivo SQLite recem-criado (nada a migrar - as tabelas nem
        // existem ainda, quem chamou vai roda-las na versao atual em
        // seguida) quanto num banco legado de antes desta convencao
        // existir (tabelas ja existem, precisam so ser marcadas como v1,
        // sem rodar migracao nenhuma). Distingue pela presenca da tabela
        // "oils".
        QSqlQuery tableCheck(database);
        tableCheck.exec(QStringLiteral(
            "SELECT name FROM sqlite_master WHERE type='table' AND name='oils';"));
        const bool tablesExist = tableCheck.next();
        tableCheck.finish();

        if (!tablesExist) {
            QSqlQuery setVersion(database);
            if (!setVersion.exec(QStringLiteral("PRAGMA user_version = %1;").arg(kCurrentSchemaVersion))) {
                const QString msg = QStringLiteral("Falha ao marcar a versao do schema num banco novo.");
                if (errorMessage)
                    *errorMessage = msg;
                qWarning() << "DatabaseManager:" << msg;
                return false;
            }
            return true;
        }

        QSqlQuery setLegacyVersion(database);
        if (!setLegacyVersion.exec(QStringLiteral("PRAGMA user_version = 1;"))) {
            const QString msg = QStringLiteral("Falha ao marcar a versao legada (v1) do schema.");
            if (errorMessage)
                *errorMessage = msg;
            qWarning() << "DatabaseManager:" << msg;
            return false;
        }
        version = 1;
        if (version == kCurrentSchemaVersion)
            return true;
    }

    // version esta entre 1 (inclusive) e kCurrentSchemaVersion (exclusive)
    // neste ponto - roda cada passo pendente em sequencia, cada um na
    // propria transacao. user_version so avanca depois do commit daquele
    // passo especifico (a propria PRAGMA user_version = N fica dentro da
    // mesma transacao do DDL/DML do passo, entao um rollback desfaz os
    // dois juntos).
    if (!backupDatabase(database, QStringLiteral("migracao"))) {
        if (errorMessage)
            *errorMessage = backupFailureMessage();
        return false;
    }

    const ForeignKeysOffGuard foreignKeysOff(database);
    for (int step = version; step < kCurrentSchemaVersion; ++step) {
        if (!database.transaction()) {
            const QString msg = QStringLiteral("Falha ao iniciar transacao pro passo de migracao %1 -> %2.")
                .arg(step).arg(step + 1);
            if (errorMessage)
                *errorMessage = msg;
            qWarning() << "DatabaseManager:" << msg;
            return false;
        }

        QString stepError;
        if (!runMigrationStep(database, step, &stepError)) {
            database.rollback();
            const QString msg = QStringLiteral("Falha no passo de migracao %1 -> %2: %3")
                .arg(step).arg(step + 1).arg(stepError);
            if (errorMessage)
                *errorMessage = msg;
            qWarning() << "DatabaseManager:" << msg;
            return false;
        }

        // Com foreign_keys OFF nada impede um passo de deixar filho orfao -
        // confere antes de confirmar, e reverte se sobrar algum.
        QSqlQuery fkCheck(database);
        if (!fkCheck.exec(QStringLiteral("PRAGMA foreign_key_check;")) || fkCheck.next()) {
            database.rollback();
            const QString msg = QStringLiteral(
                "Passo de migracao %1 -> %2 deixaria referencia orfa (foreign_key_check) - revertido.")
                .arg(step).arg(step + 1);
            if (errorMessage)
                *errorMessage = msg;
            qWarning() << "DatabaseManager:" << msg;
            return false;
        }

        QSqlQuery bumpVersion(database);
        if (!bumpVersion.exec(QStringLiteral("PRAGMA user_version = %1;").arg(step + 1))) {
            database.rollback();
            const QString msg = QStringLiteral(
                "Passo de migracao %1 -> %2 aplicado, mas falha ao atualizar user_version - revertido.")
                .arg(step).arg(step + 1);
            if (errorMessage)
                *errorMessage = msg;
            qWarning() << "DatabaseManager:" << msg;
            return false;
        }

        if (!database.commit()) {
            database.rollback();
            const QString msg = QStringLiteral("Falha ao confirmar o passo de migracao %1 -> %2.")
                .arg(step).arg(step + 1);
            if (errorMessage)
                *errorMessage = msg;
            qWarning() << "DatabaseManager:" << msg;
            return false;
        }
    }

    return true;
}

bool DatabaseManager::checkSchemaVersionReadOnly(QSqlDatabase &database, QString *errorMessage)
{
    QSqlQuery versionQuery(database);
    if (!versionQuery.exec(QStringLiteral("PRAGMA user_version;")) || !versionQuery.next()) {
        const QString msg = QStringLiteral("Falha ao ler a versao do schema (PRAGMA user_version).");
        if (errorMessage)
            *errorMessage = msg;
        qWarning() << "DatabaseManager:" << msg;
        return false;
    }

    const int version = versionQuery.value(0).toInt();
    if (version > kCurrentSchemaVersion) {
        const QString msg = QStringLiteral(
            "Este banco de dados foi criado por uma versao mais nova do GeoForense "
            "(schema versao %1, esta versao do programa entende ate a versao %2). "
            "Atualize o programa antes de usar este banco.")
            .arg(version).arg(kCurrentSchemaVersion);
        if (errorMessage)
            *errorMessage = msg;
        qWarning() << "DatabaseManager:" << msg;
        return false;
    }

    return true;
}

bool DatabaseManager::runMigrationStep(QSqlDatabase &database, int fromVersion, QString *stepError)
{
    // Roda dentro da transacao que migrateIfNeeded() ja abriu - nao chamar
    // transaction()/commit() aqui dentro. Quando kCurrentSchemaVersion
    // subir, adicione o "case N:" que migra da versao N pra N+1.
    switch (fromVersion) {
    case 1:
        return migrateV1ToV2(database, stepError);
    case 2:
        return migrateV2ToV3(database, stepError);
    case 3:
        return migrateV3ToV4(database, stepError);
    case 4:
        // Mesma reconstrucao de oils do 3->4 (oilsTableSql() le o dominio
        // atual de Oil::validTypes()) - so o CHECK de type muda.
        return migrateV3ToV4(database, stepError);
    case 5:
        // 5 -> 6: "Natural" -> "Oleo cru" (renomeado no INSERT ... SELECT).
        return migrateV3ToV4(database, stepError);
    default:
        if (stepError)
            *stepError = QStringLiteral("Passo de migracao desconhecido (versao %1).").arg(fromVersion);
        return false;
    }
}

// 1 -> 2: correcao do achado C3 da auditoria. saveRatio() era INSERT puro
// e a tabela nao tinha unicidade, entao recalcular uma razao empilhava uma
// linha nova em vez de atualizar a existente; como MultivariateMatrixBuilder
// (PCA/dendrograma) e CorrelationService (ranking por RSD) leem ORDER BY id
// e ficam com a PRIMEIRA ocorrencia, o valor antigo e' que continuava
// valendo. Deduplica primeiro, depois cria o indice UNIQUE que passa a
// impedir a duplicata e serve de alvo do ON CONFLICT do upsert novo.
bool DatabaseManager::migrateV1ToV2(QSqlDatabase &database, QString *stepError)
{
    // Mantem a linha de id MAIS ALTO de cada par (oil_id, formula) - e a
    // mais recente, isto e', o recalculo que o usuario mandou fazer por
    // ultimo e que deveria estar valendo desde o inicio.
    QSqlQuery dedupe(database);
    if (!dedupe.exec(QStringLiteral(
            "DELETE FROM oil_ratios WHERE id NOT IN ("
            "    SELECT MAX(id) FROM oil_ratios GROUP BY oil_id, formula"
            ");"))) {
        if (stepError)
            *stepError = dedupe.lastError().text();
        return false;
    }
    const int removidas = dedupe.numRowsAffected();

    QSqlQuery index(database);
    if (!index.exec(QStringLiteral(
            "CREATE UNIQUE INDEX IF NOT EXISTS idx_oil_ratios_oil_formula "
            "ON oil_ratios (oil_id, formula);"))) {
        if (stepError)
            *stepError = index.lastError().text();
        return false;
    }

    qInfo() << "DatabaseManager: migracao 1 -> 2 concluida -" << removidas
            << "razao(oes) duplicada(s) removida(s) de oil_ratios;"
            << "indice UNIQUE (oil_id, formula) criado.";
    return true;
}

// 2 -> 3: achado M2 da auditoria. compound_measurements e' sempre lida por
// oil_id (GeochemistryRepository::getCompoundsByOil(), copia do
// MergeService, ON DELETE CASCADE ao excluir amostra) e nao tinha indice,
// entao cada leitura varria a tabela inteira. So DDL - nenhum dado muda.
bool DatabaseManager::migrateV2ToV3(QSqlDatabase &database, QString *stepError)
{
    QSqlQuery index(database);
    if (!index.exec(QStringLiteral(
            "CREATE INDEX IF NOT EXISTS idx_compound_measurements_oil_id "
            "ON compound_measurements (oil_id);"))) {
        if (stepError)
            *stepError = index.lastError().text();
        return false;
    }

    qInfo() << "DatabaseManager: migracao 2 -> 3 concluida -"
            << "indice compound_measurements(oil_id) criado.";
    return true;
}
