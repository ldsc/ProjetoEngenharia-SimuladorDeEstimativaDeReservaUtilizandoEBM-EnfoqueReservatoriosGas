// Regressao do achado C3 da auditoria: recalcular uma razao empilhava uma
// linha nova em oil_ratios em vez de atualizar a existente, e como todo
// consumidor le ORDER BY id e fica com a PRIMEIRA ocorrencia, o valor
// ANTIGO e' que continuava valendo em PCA, dendrograma e ranking por RSD.
//
// Cobre as duas metades da correcao:
//   - schema v2: indice UNIQUE (oil_id, formula) + passo de migracao 1->2
//     que deduplica antes de criar o indice;
//   - GeochemistryRepository::saveRatio() como upsert de verdade.
//
// E confirma a parte 3 do pedido: com unicidade garantida no banco,
// MultivariateMatrixBuilder (PCA/dendrograma) e CorrelationService
// (ranking por RSD) passam a ler o valor novo sem precisar de mudanca
// nenhuma neles.
//
// Sem interface e sem Qt Widgets.

#include "CorrelationService.h"
#include "DatabaseManager.h"
#include "GeochemistryRepository.h"
#include "GeochemistryService.h"
#include "MultivariateMatrixBuilder.h"
#include "Oil.h"
#include "OilRatio.h"
#include "OilRepository.h"
#include "OilService.h"

#include <QDateTime>
#include <QMap>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QString>
#include <QTemporaryDir>
#include <QVariant>
#include <QtTest>

class TestOilRatioUniqueness : public QObject
{
    Q_OBJECT

private slots:
    void init();
    void cleanup();

    void salvarDuasVezesAtualizaEmVezDeDuplicar();
    void consumidoresLeemOValorNovo();
    void migracaoV1ParaV2DeduplicaMantendoAMaisRecente();

private:
    static int contarLinhas(int oilId, const QString &formula)
    {
        QSqlQuery query(DatabaseManager::instance().getDatabase());
        query.prepare(QStringLiteral(
            "SELECT COUNT(*) FROM oil_ratios WHERE oil_id = :oil_id AND formula = :formula"));
        query.bindValue(QStringLiteral(":oil_id"), oilId);
        query.bindValue(QStringLiteral(":formula"), formula);
        if (!query.exec() || !query.next())
            return -1;
        return query.value(0).toInt();
    }

    static double valorNoBanco(int oilId, const QString &formula)
    {
        QSqlQuery query(DatabaseManager::instance().getDatabase());
        query.prepare(QStringLiteral(
            "SELECT value FROM oil_ratios WHERE oil_id = :oil_id AND formula = :formula"));
        query.bindValue(QStringLiteral(":oil_id"), oilId);
        query.bindValue(QStringLiteral(":formula"), formula);
        if (!query.exec() || !query.next())
            return -1.0;
        return query.value(0).toDouble();
    }

    // Amostra minima valida, so pra existir um oil_id real (oil_ratios tem
    // FK com ON DELETE CASCADE).
    static int criarAmostra(OilRepository &repositorio, const QString &nome)
    {
        Oil oil;
        oil.setName(nome);
        oil.setType(QStringLiteral("Óleo cru"));
        oil.setStatus(QStringLiteral("Fresco"));
        oil.setCreatedAt(QDateTime::currentDateTime());
        if (!repositorio.saveOil(oil))
            return -1;
        return oil.id();
    }

    QString m_dbPath;
    QTemporaryDir m_dir;
    int m_contador = 0;
};

void TestOilRatioUniqueness::init()
{
    QVERIFY2(m_dir.isValid(), "nao foi possivel criar o diretorio temporario");
    m_dbPath = m_dir.filePath(QStringLiteral("bdlgqf_ratio_%1.db").arg(++m_contador));
}

void TestOilRatioUniqueness::cleanup()
{
    DatabaseManager::instance().close();
}

// O caso central: mesma (oil_id, formula) salva duas vezes com valores
// diferentes deixa UMA linha, com o valor novo.
void TestOilRatioUniqueness::salvarDuasVezesAtualizaEmVezDeDuplicar()
{
    QVERIFY2(DatabaseManager::instance().initialize(m_dbPath),
        qPrintable(DatabaseManager::instance().lastError()));

    OilRepository oilRepo;
    const int oilId = criarAmostra(oilRepo, QStringLiteral("Amostra Campo A-17"));
    QVERIFY(oilId > 0);

    GeochemistryRepository repositorio;

    const QString formula = QStringLiteral("Ts/(Ts + Tm)");

    OilRatio primeira;
    primeira.oilId = oilId;
    primeira.name = formula;
    primeira.formula = formula;
    primeira.value = 2.97; // valor antigo, o que ficava "grudado" antes
    primeira.isManual = false;
    QVERIFY2(repositorio.saveRatio(primeira), qPrintable(repositorio.lastError()));
    QVERIFY(primeira.id > 0);
    QCOMPARE(contarLinhas(oilId, formula), 1);

    OilRatio recalculada;
    recalculada.oilId = oilId;
    recalculada.name = formula;
    recalculada.formula = formula;
    recalculada.value = 0.88; // recalculo do usuario
    recalculada.isManual = true;
    QVERIFY2(repositorio.saveRatio(recalculada), qPrintable(repositorio.lastError()));

    // Uma linha so, com o valor novo.
    QCOMPARE(contarLinhas(oilId, formula), 1);
    QCOMPARE(valorNoBanco(oilId, formula), 0.88);

    // O upsert reaproveita a linha existente, entao o id tem que ser o
    // mesmo - lastInsertId() nao serve no ramo UPDATE, por isso saveRatio()
    // busca o id pela chave.
    QCOMPARE(recalculada.id, primeira.id);

    // E as outras colunas acompanharam.
    const QVector<OilRatio> lidas = repositorio.getRatiosByOil(oilId);
    QCOMPARE(lidas.size(), 1);
    QCOMPARE(lidas.first().value, 0.88);
    QCOMPARE(lidas.first().isManual, true);

    // Uma formula diferente na mesma amostra continua sendo linha nova.
    OilRatio outra;
    outra.oilId = oilId;
    outra.name = QStringLiteral("Pr/Ph");
    outra.formula = QStringLiteral("Pr/Ph");
    outra.value = 1.42;
    QVERIFY2(repositorio.saveRatio(outra), qPrintable(repositorio.lastError()));
    QCOMPARE(repositorio.getRatiosByOil(oilId).size(), 2);
}

// Parte 3 do pedido: os dois consumidores citados no achado passam a ler o
// valor novo, sem alteracao neles.
void TestOilRatioUniqueness::consumidoresLeemOValorNovo()
{
    QVERIFY2(DatabaseManager::instance().initialize(m_dbPath),
        qPrintable(DatabaseManager::instance().lastError()));

    OilRepository oilRepo;
    OilService oilService(&oilRepo);
    GeochemistryRepository geoRepo;
    GeochemistryService geoService(&geoRepo, &oilRepo, &oilService);

    const int oilId = criarAmostra(oilRepo, QStringLiteral("Amostra Campo A-17"));
    QVERIFY(oilId > 0);

    const QString formula = QStringLiteral("Ts/(Ts + Tm)");

    OilRatio ratio;
    ratio.oilId = oilId;
    ratio.name = formula;
    ratio.formula = formula;
    ratio.value = 2.97;
    QVERIFY2(geoRepo.saveRatio(ratio), qPrintable(geoRepo.lastError()));

    ratio.value = 0.88; // recalculo
    QVERIFY2(geoRepo.saveRatio(ratio), qPrintable(geoRepo.lastError()));

    // MultivariateMatrixBuilder (PCA e dendrograma) - le por formula.
    const QVector<QMap<QString, double>> porAmostra =
        MultivariateMatrixBuilder::loadRatiosPerOil(&geoService, {oilId});
    QCOMPARE(porAmostra.size(), 1);
    QVERIFY(porAmostra.first().contains(formula));
    QCOMPARE(porAmostra.first().value(formula), 0.88);

    // CorrelationService (ranking por RSD) - mesma leitura, pelo caminho
    // publico valuesForOil(). "razão" e' o modo de biomarcador por razao.
    CorrelationService correlacao(&geoService, &oilService);
    const QMap<QString, double> valores =
        correlacao.valuesForOil(oilId, {formula}, QString::fromUtf8("razão"));
    QVERIFY(valores.contains(formula));
    QCOMPARE(valores.value(formula), 0.88);
}

// Passo 1 -> 2 da migracao sobre um banco que ja tem duplicata: mantem a
// linha de id mais alto (a mais recente) e cria o indice UNIQUE.
void TestOilRatioUniqueness::migracaoV1ParaV2DeduplicaMantendoAMaisRecente()
{
    const QString conexao = QStringLiteral("fixture_v1");
    {
        QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), conexao);
        db.setDatabaseName(m_dbPath);
        QVERIFY2(db.open(), qPrintable(db.lastError().text()));

        QSqlQuery q(db);
        // Schema v1: oil_ratios SEM o indice UNIQUE.
        QVERIFY(q.exec(QStringLiteral(
            "CREATE TABLE oils (id INTEGER PRIMARY KEY AUTOINCREMENT, name TEXT NOT NULL,"
            " country TEXT, basin TEXT, formation TEXT, type TEXT NOT NULL, status TEXT NOT NULL,"
            " discovery_year INTEGER, depth REAL, api_gravity REAL, latitude REAL, longitude REAL,"
            " fid_image BLOB, ms_image BLOB, created_at TEXT);")));
        QVERIFY(q.exec(QStringLiteral(
            "CREATE TABLE oil_ratios (id INTEGER PRIMARY KEY AUTOINCREMENT, oil_id INTEGER NOT NULL,"
            " name TEXT NOT NULL, formula TEXT NOT NULL, value REAL NOT NULL,"
            " is_manual INTEGER NOT NULL DEFAULT 0,"
            " FOREIGN KEY (oil_id) REFERENCES oils(id) ON DELETE CASCADE);")));
        // Todo banco real tem compound_measurements desde a Fase 1 - e o
        // passo 2->3 (achado M2) indexa essa tabela na mesma migracao.
        QVERIFY(q.exec(QStringLiteral(
            "CREATE TABLE compound_measurements (id INTEGER PRIMARY KEY AUTOINCREMENT,"
            " oil_id INTEGER NOT NULL, compound_name TEXT NOT NULL, category TEXT,"
            " source TEXT NOT NULL, area REAL NOT NULL, retention_time REAL,"
            " peak_number INTEGER, width REAL, start_time REAL, end_time REAL,"
            " FOREIGN KEY (oil_id) REFERENCES oils(id) ON DELETE CASCADE);")));
        QVERIFY(q.exec(QStringLiteral(
            "INSERT INTO oils (id, name, type, status) VALUES (1, 'A-17', 'Natural', 'Fresco');")));

        // Duplicata como a do banco real: mesmo par, ids diferentes, o
        // valor certo e' o do id mais alto.
        QVERIFY(q.exec(QStringLiteral(
            "INSERT INTO oil_ratios (id, oil_id, name, formula, value, is_manual) VALUES"
            " (101, 1, 'Ts/Tm', 'Ts/Tm', 2.97, 0),"
            " (661, 1, 'Ts/Tm', 'Ts/Tm', 0.88, 0),"
            " (205, 1, 'Pr/Ph', 'Pr/Ph', 1.42, 0);")));
        QVERIFY(q.exec(QStringLiteral("PRAGMA user_version = 1;")));

        db.close();
    }
    QSqlDatabase::removeDatabase(conexao);

    // initialize() roda migrateIfNeeded(), que dispara o passo 1 -> 2 (e
    // os seguintes, ate kCurrentSchemaVersion).
    QVERIFY2(DatabaseManager::instance().initialize(m_dbPath),
        qPrintable(DatabaseManager::instance().lastError()));

    QSqlQuery check(DatabaseManager::instance().getDatabase());
    QVERIFY(check.exec(QStringLiteral("PRAGMA user_version;")) && check.next());
    QCOMPARE(check.value(0).toInt(), DatabaseManager::kCurrentSchemaVersion);

    // A duplicata virou uma linha, com o valor da mais recente.
    QCOMPARE(contarLinhas(1, QStringLiteral("Ts/Tm")), 1);
    QCOMPARE(valorNoBanco(1, QStringLiteral("Ts/Tm")), 0.88);

    // A razao que nao estava duplicada ficou intacta.
    QCOMPARE(contarLinhas(1, QStringLiteral("Pr/Ph")), 1);
    QCOMPARE(valorNoBanco(1, QStringLiteral("Pr/Ph")), 1.42);

    // E o indice UNIQUE existe de fato: INSERT cru duplicando tem que
    // falhar agora.
    QSqlQuery dup(DatabaseManager::instance().getDatabase());
    dup.prepare(QStringLiteral(
        "INSERT INTO oil_ratios (oil_id, name, formula, value, is_manual)"
        " VALUES (1, 'Ts/Tm', 'Ts/Tm', 9.99, 0)"));
    QVERIFY2(!dup.exec(), "o indice UNIQUE (oil_id, formula) nao esta valendo");
}

QTEST_GUILESS_MAIN(TestOilRatioUniqueness)

#include "tst_OilRatioUniqueness.moc"
