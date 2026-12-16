#include "DatabaseManager.h"

#include <QCoreApplication>
#include <QDebug>
#include <QSettings>
#include <QSqlError>
#include <QSqlQuery>

namespace {
const QString kLastUsedPathKey = QStringLiteral("database/lastUsedPath");
const QString kSkipFirstRunDialogKey = QStringLiteral("database/skipFirstRunDialog");
}

DatabaseManager &DatabaseManager::instance()
{
    static DatabaseManager instance;
    return instance;
}

QString DatabaseManager::lastUsedPath()
{
    const QSettings settings;
    return settings.value(kLastUsedPathKey).toString();
}

void DatabaseManager::setLastUsedPath(const QString &path)
{
    QSettings settings;
    settings.setValue(kLastUsedPathKey, path);
}

bool DatabaseManager::skipFirstRunDialog()
{
    const QSettings settings;
    return settings.value(kSkipFirstRunDialogKey, false).toBool();
}

void DatabaseManager::setSkipFirstRunDialog(bool skip)
{
    QSettings settings;
    settings.setValue(kSkipFirstRunDialogKey, skip);
}

bool DatabaseManager::initialize(const QString &dbPath)
{
    if (m_initialized)
        return true;

    m_database = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"));
    m_database.setDatabaseName(dbPath);

    if (!m_database.open()) {
        m_lastError = m_database.lastError().text();
        qWarning() << "DatabaseManager: falha ao abrir" << dbPath << "-" << m_lastError;
        return false;
    }

    if (!enableForeignKeys(m_database)) {
        m_lastError = QCoreApplication::translate("DatabaseManager", "Falha ao habilitar foreign_keys.");
        m_database.close();
        return false;
    }

    // migrateIfNeeded() roda ANTES de createTablesIfNotExist() de proposito
    // - e o que permite distinguir "banco novo de verdade" (tabelas ainda
    // nao existem) de "banco legado" (tabelas ja existem, versao 0) e,
    // principalmente, recusar um banco de versao futura antes de tocar em
    // qualquer schema (ver comentario em DatabaseManager.h).
    if (!migrateIfNeeded(m_database, &m_lastError)) {
        qWarning() << "DatabaseManager: falha na migracao de schema -" << m_lastError;
        m_database.close();
        return false;
    }

    if (!createTablesIfNotExist(m_database)) {
        m_lastError = QCoreApplication::translate("DatabaseManager",
            "Falha ao criar/verificar as tabelas do banco.");
        m_database.close();
        return false;
    }

    m_initialized = true;
    return true;
}

void DatabaseManager::close()
{
    const QString connectionName = m_database.connectionName();
    if (m_database.isOpen())
        m_database.close();
    // Solta a referencia antes de removeDatabase() - QSqlDatabase avisa
    // se remover uma conexao enquanto ainda existe copia dela por perto.
    m_database = QSqlDatabase();
    if (!connectionName.isEmpty())
        QSqlDatabase::removeDatabase(connectionName);
    m_initialized = false;
}

QSqlDatabase DatabaseManager::getDatabase() const
{
    return m_database;
}

bool DatabaseManager::isConnected() const
{
    return m_initialized && m_database.isOpen();
}

bool DatabaseManager::enableForeignKeys(QSqlDatabase &database)
{
    QSqlQuery query(database);
    if (!query.exec(QStringLiteral("PRAGMA foreign_keys = ON;"))) {
        qWarning() << "DatabaseManager: falha ao habilitar foreign_keys -"
                    << query.lastError().text();
        return false;
    }
    return true;
}

bool DatabaseManager::createTablesIfNotExist(QSqlDatabase &database)
{
    // DDL de oils (com o CHECK de dominio de type/status, schema v4) mora
    // em oilsTableSql() - DatabaseManagerOilsDomain.cpp.
    const QString kCreateOils = oilsTableSql(QStringLiteral("oils"));

    // CompoundMeasurement e OilRatio (Fase 5) - schema completo desde a v1,
    // mais barato acertar agora do que fazer ALTER TABLE depois
    // (Planejamento.md). peak_number/width/start_time/end_time sao dados
    // brutos do pico reportados pelo instrumento - guardados mesmo sem uso
    // imediato nos calculos atuais.
    static const QString kCreateCompoundMeasurements = QStringLiteral(
        "CREATE TABLE IF NOT EXISTS compound_measurements ("
        "    id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "    oil_id INTEGER NOT NULL,"
        "    compound_name TEXT NOT NULL,"
        "    category TEXT,"
        "    source TEXT NOT NULL,"
        "    area REAL NOT NULL,"
        "    retention_time REAL,"
        "    peak_number INTEGER,"
        "    width REAL,"
        "    start_time REAL,"
        "    end_time REAL,"
        "    FOREIGN KEY (oil_id) REFERENCES oils(id) ON DELETE CASCADE"
        ");");

    // formula (texto livre, ex.: "Ts/(Ts + Tm)") substitui o par fixo
    // numerator_compound/denominator_compound - razoes reais da literatura
    // nao sao sempre uma divisao simples entre dois compostos.
    static const QString kCreateOilRatios = QStringLiteral(
        "CREATE TABLE IF NOT EXISTS oil_ratios ("
        "    id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "    oil_id INTEGER NOT NULL,"
        "    name TEXT NOT NULL,"
        "    formula TEXT NOT NULL,"
        "    value REAL NOT NULL,"
        "    is_manual INTEGER NOT NULL DEFAULT 0,"
        "    FOREIGN KEY (oil_id) REFERENCES oils(id) ON DELETE CASCADE"
        ");");

    // Classificacao e manual (usuario decide, ClassificationService so
    // sugere) e vale no maximo uma por amostra - oil_id UNIQUE, sem
    // historico: classificar de novo sobrescreve (ver
    // ClassificationRepository::saveClassification, que faz upsert).
    static const QString kCreateOilClassifications = QStringLiteral(
        "CREATE TABLE IF NOT EXISTS oil_classifications ("
        "    id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "    oil_id INTEGER NOT NULL UNIQUE,"
        "    category TEXT NOT NULL,"
        "    notes TEXT,"
        "    classified_at TEXT NOT NULL,"
        "    FOREIGN KEY (oil_id) REFERENCES oils(id) ON DELETE CASCADE"
        ");");

    // Indice UNIQUE de oil_ratios (schema v2, achado C3 da auditoria) - uma
    // razao por (amostra, formula), o que torna saveRatio() um upsert de
    // verdade em vez de empilhar linha nova a cada recalculo. Precisa estar
    // AQUI tambem, e nao so no passo 1->2 de runMigrationStep(): num banco
    // novo migrateIfNeeded() carimba user_version direto e nao roda passo
    // nenhum, entao sem isto o banco nasceria sem o indice e o ON CONFLICT
    // do upsert nao teria alvo.
    static const QString kCreateOilRatiosUniqueIndex = QStringLiteral(
        "CREATE UNIQUE INDEX IF NOT EXISTS idx_oil_ratios_oil_formula "
        "ON oil_ratios (oil_id, formula);");

    // Indice de compound_measurements(oil_id) (schema v3, achado M2) - mesmo
    // motivo de estar aqui e tambem no passo 2->3 que o indice acima.
    static const QString kCreateCompoundMeasurementsOilIdIndex = QStringLiteral(
        "CREATE INDEX IF NOT EXISTS idx_compound_measurements_oil_id "
        "ON compound_measurements (oil_id);");

    if (!database.transaction())
        return false;

    QSqlQuery query(database);
    const bool ok = query.exec(kCreateOils)
        && query.exec(kCreateCompoundMeasurements)
        && query.exec(kCreateOilRatios)
        && query.exec(kCreateOilClassifications)
        && query.exec(kCreateOilRatiosUniqueIndex)
        && query.exec(kCreateCompoundMeasurementsOilIdIndex)
        && createLabTables(database);

    if (!ok) {
        qWarning() << "DatabaseManager: falha ao criar tabelas -"
                    << query.lastError().text();
        database.rollback();
        return false;
    }

    return database.commit();
}
