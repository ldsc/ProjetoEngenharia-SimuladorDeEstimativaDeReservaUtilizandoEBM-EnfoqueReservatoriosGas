// Regressao do achado M2 da auditoria: compound_measurements e' sempre lida
// por oil_id (getCompoundsByOil, copia do MergeService, ON DELETE CASCADE)
// e nao tinha indice nessa coluna - cada leitura varria a tabela inteira.
//
// Cobre as duas portas de entrada do indice (schema v3):
//   - banco novo: createTablesIfNotExist() ja cria o indice;
//   - banco v2 existente: passo de migracao 2->3, sem mexer em dado.
// E confirma pelo EXPLAIN QUERY PLAN que o SQLite de fato usa o indice na
// consulta real de GeochemistryRepository::getCompoundsByOil().
//
// Sem interface e sem Qt Widgets.

#include "DatabaseManager.h"

#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QString>
#include <QTemporaryDir>
#include <QVariant>
#include <QtTest>

class TestCompoundMeasurementIndex : public QObject
{
    Q_OBJECT

private slots:
    void init();
    void cleanup();

    void bancoNovoNasceComIndice();
    void migracaoV2ParaV3CriaIndiceSemTocarEmDado();

private:
    static bool indiceExiste()
    {
        QSqlQuery query(DatabaseManager::instance().getDatabase());
        return query.exec(QStringLiteral(
                   "SELECT name FROM sqlite_master WHERE type = 'index' "
                   "AND name = 'idx_compound_measurements_oil_id' "
                   "AND tbl_name = 'compound_measurements';"))
            && query.next();
    }

    // Mesma consulta de GeochemistryRepository::getCompoundsByOil().
    static QString planoDaConsultaPorAmostra()
    {
        QSqlQuery query(DatabaseManager::instance().getDatabase());
        if (!query.exec(QStringLiteral(
                "EXPLAIN QUERY PLAN SELECT id, oil_id, compound_name, category, source, area, "
                "retention_time, peak_number, width, start_time, end_time "
                "FROM compound_measurements WHERE oil_id = 1 ORDER BY id")))
            return QString();
        QStringList linhas;
        while (query.next())
            linhas << query.value(3).toString();
        return linhas.join(QStringLiteral(" | "));
    }

    QString m_dbPath;
    QTemporaryDir m_dir;
    int m_contador = 0;
};

void TestCompoundMeasurementIndex::init()
{
    QVERIFY2(m_dir.isValid(), "nao foi possivel criar o diretorio temporario");
    m_dbPath = m_dir.filePath(QStringLiteral("bdlgqf_index_%1.db").arg(++m_contador));
}

void TestCompoundMeasurementIndex::cleanup()
{
    DatabaseManager::instance().close();
}

void TestCompoundMeasurementIndex::bancoNovoNasceComIndice()
{
    QVERIFY2(DatabaseManager::instance().initialize(m_dbPath),
        qPrintable(DatabaseManager::instance().lastError()));

    QVERIFY2(indiceExiste(), "banco novo nasceu sem idx_compound_measurements_oil_id");

    const QString plano = planoDaConsultaPorAmostra();
    QVERIFY2(plano.contains(QStringLiteral("idx_compound_measurements_oil_id")),
        qPrintable(QStringLiteral("consulta por oil_id nao usa o indice: ") + plano));
}

// Banco v2 (com o UNIQUE de oil_ratios da C3, sem o indice de compostos) e
// dado real dentro: a migracao cria o indice e nao altera nenhuma linha.
void TestCompoundMeasurementIndex::migracaoV2ParaV3CriaIndiceSemTocarEmDado()
{
    const QString conexao = QStringLiteral("fixture_v2");
    {
        QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), conexao);
        db.setDatabaseName(m_dbPath);
        QVERIFY2(db.open(), qPrintable(db.lastError().text()));

        QSqlQuery q(db);
        QVERIFY(q.exec(QStringLiteral(
            "CREATE TABLE oils (id INTEGER PRIMARY KEY AUTOINCREMENT, name TEXT NOT NULL,"
            " country TEXT, basin TEXT, formation TEXT, type TEXT NOT NULL, status TEXT NOT NULL,"
            " discovery_year INTEGER, depth REAL, api_gravity REAL, latitude REAL, longitude REAL,"
            " fid_image BLOB, ms_image BLOB, created_at TEXT);")));
        QVERIFY(q.exec(QStringLiteral(
            "CREATE TABLE compound_measurements (id INTEGER PRIMARY KEY AUTOINCREMENT,"
            " oil_id INTEGER NOT NULL, compound_name TEXT NOT NULL, category TEXT,"
            " source TEXT NOT NULL, area REAL NOT NULL, retention_time REAL,"
            " peak_number INTEGER, width REAL, start_time REAL, end_time REAL,"
            " FOREIGN KEY (oil_id) REFERENCES oils(id) ON DELETE CASCADE);")));
        QVERIFY(q.exec(QStringLiteral(
            "CREATE TABLE oil_ratios (id INTEGER PRIMARY KEY AUTOINCREMENT, oil_id INTEGER NOT NULL,"
            " name TEXT NOT NULL, formula TEXT NOT NULL, value REAL NOT NULL,"
            " is_manual INTEGER NOT NULL DEFAULT 0,"
            " FOREIGN KEY (oil_id) REFERENCES oils(id) ON DELETE CASCADE);")));
        QVERIFY(q.exec(QStringLiteral(
            "CREATE UNIQUE INDEX idx_oil_ratios_oil_formula ON oil_ratios (oil_id, formula);")));
        QVERIFY(q.exec(QStringLiteral(
            "INSERT INTO oils (id, name, type, status) VALUES (1, 'A-17', 'Natural', 'Fresco'),"
            " (2, 'B-03', 'Natural', 'Fresco');")));
        QVERIFY(q.exec(QStringLiteral(
            "INSERT INTO compound_measurements (oil_id, compound_name, source, area) VALUES"
            " (1, 'Pristano', 'FID', 12450.5), (1, 'Fitano', 'FID', 8730.0),"
            " (2, 'Ts', 'MS', 310.2);")));
        QVERIFY(q.exec(QStringLiteral("PRAGMA user_version = 2;")));

        db.close();
    }
    QSqlDatabase::removeDatabase(conexao);

    // initialize() roda migrateIfNeeded(), que dispara o passo 2 -> 3 (e
    // os seguintes, ate kCurrentSchemaVersion).
    QVERIFY2(DatabaseManager::instance().initialize(m_dbPath),
        qPrintable(DatabaseManager::instance().lastError()));

    QSqlQuery check(DatabaseManager::instance().getDatabase());
    QVERIFY(check.exec(QStringLiteral("PRAGMA user_version;")) && check.next());
    QCOMPARE(check.value(0).toInt(), DatabaseManager::kCurrentSchemaVersion);

    QVERIFY2(indiceExiste(), "passo 2->3 nao criou idx_compound_measurements_oil_id");

    QSqlQuery dados(DatabaseManager::instance().getDatabase());
    QVERIFY(dados.exec(QStringLiteral(
        "SELECT COUNT(*), SUM(area) FROM compound_measurements;")) && dados.next());
    QCOMPARE(dados.value(0).toInt(), 3);
    QCOMPARE(dados.value(1).toDouble(), 12450.5 + 8730.0 + 310.2);

    const QString plano = planoDaConsultaPorAmostra();
    QVERIFY2(plano.contains(QStringLiteral("idx_compound_measurements_oil_id")),
        qPrintable(QStringLiteral("consulta por oil_id nao usa o indice: ") + plano));
}

QTEST_GUILESS_MAIN(TestCompoundMeasurementIndex)

#include "tst_CompoundMeasurementIndex.moc"
