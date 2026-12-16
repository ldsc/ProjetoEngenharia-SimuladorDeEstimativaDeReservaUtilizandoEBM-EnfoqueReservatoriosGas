// Regressao do achado C2 da auditoria (dominio de type/status), nas camadas
// sem interface - o dialogo fica em tst_AddOilDialogDomain.cpp:
//   - Oil::isValid() confere type/status contra Oil::validTypes()/
//     validStatuses(), com caixa;
//   - schema v4: CHECK em oils rejeita valor invalido gravado direto pelo
//     OilRepository (que nao chama isValid() - quem barra e' o banco);
//   - passo de migracao 3->4: reconstroi oils sem perder filhos (o DROP com
//     foreign_keys ligado apagaria tudo em cascata) nem o AUTOINCREMENT, e
//     recusa migrar - listando - se ja houver amostra fora do dominio;
//   - MergeService recusa a mesclagem inteira quando alguma amostra
//     escolhida do banco externo tem type/status fora do dominio.
//
// Sem interface e sem Qt Widgets.

#include "DatabaseManager.h"
#include "MergeService.h"
#include "Oil.h"
#include "OilRepository.h"

#include <QDateTime>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QString>
#include <QStringList>
#include <QTemporaryDir>
#include <QVariant>
#include <QtTest>

class TestOilDomain : public QObject
{
    Q_OBJECT

private slots:
    void init();
    void cleanup();

    void isValidConfereDominioComCaixa();
    void checkDoBancoRejeitaGravacaoDiretaPeloRepositorio();
    void migracaoV3ParaV4PreservaFilhosESequencia();
    void migracaoV3ParaV4RecusaAmostraForaDoDominio();
    void mergeRecusaAmostraForaDoDominioSemCopiarNada();

private:
    // Banco no schema v3 (antes do CHECK), com as quatro tabelas - o que um
    // .db existente, ou de outro laboratorio, tem de fato. oilsSql insere as
    // amostras; filhos de exemplo sempre penduram na amostra id 1.
    static bool criarBancoV3(const QString &caminho, const QString &oilsSql)
    {
        const QString conexao = QStringLiteral("fixture_v3");
        bool ok = false;
        {
            QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), conexao);
            db.setDatabaseName(caminho);
            if (db.open()) {
                QSqlQuery q(db);
                ok = q.exec(QStringLiteral(
                         "CREATE TABLE oils (id INTEGER PRIMARY KEY AUTOINCREMENT, name TEXT NOT NULL,"
                         " country TEXT, basin TEXT, formation TEXT, type TEXT NOT NULL,"
                         " status TEXT NOT NULL, discovery_year INTEGER, depth REAL, api_gravity REAL,"
                         " latitude REAL, longitude REAL, fid_image BLOB, ms_image BLOB, created_at TEXT);"))
                    && q.exec(QStringLiteral(
                        "CREATE TABLE compound_measurements (id INTEGER PRIMARY KEY AUTOINCREMENT,"
                        " oil_id INTEGER NOT NULL, compound_name TEXT NOT NULL, category TEXT,"
                        " source TEXT NOT NULL, area REAL NOT NULL, retention_time REAL,"
                        " peak_number INTEGER, width REAL, start_time REAL, end_time REAL,"
                        " FOREIGN KEY (oil_id) REFERENCES oils(id) ON DELETE CASCADE);"))
                    && q.exec(QStringLiteral(
                        "CREATE TABLE oil_ratios (id INTEGER PRIMARY KEY AUTOINCREMENT,"
                        " oil_id INTEGER NOT NULL, name TEXT NOT NULL, formula TEXT NOT NULL,"
                        " value REAL NOT NULL, is_manual INTEGER NOT NULL DEFAULT 0,"
                        " FOREIGN KEY (oil_id) REFERENCES oils(id) ON DELETE CASCADE);"))
                    && q.exec(QStringLiteral(
                        "CREATE TABLE oil_classifications (id INTEGER PRIMARY KEY AUTOINCREMENT,"
                        " oil_id INTEGER NOT NULL UNIQUE, category TEXT NOT NULL, notes TEXT,"
                        " classified_at TEXT NOT NULL,"
                        " FOREIGN KEY (oil_id) REFERENCES oils(id) ON DELETE CASCADE);"))
                    && q.exec(QStringLiteral(
                        "CREATE UNIQUE INDEX idx_oil_ratios_oil_formula ON oil_ratios (oil_id, formula);"))
                    && q.exec(QStringLiteral(
                        "CREATE INDEX idx_compound_measurements_oil_id ON compound_measurements (oil_id);"))
                    && q.exec(oilsSql)
                    && q.exec(QStringLiteral(
                        "INSERT INTO compound_measurements (oil_id, compound_name, source, area) VALUES"
                        " (1, 'Pristano', 'FID', 12450.5), (1, 'Fitano', 'FID', 8730.0);"))
                    && q.exec(QStringLiteral(
                        "INSERT INTO oil_ratios (oil_id, name, formula, value) VALUES (1, 'Pr/Ph', 'Pr/Ph', 1.42);"))
                    && q.exec(QStringLiteral(
                        "INSERT INTO oil_classifications (oil_id, category, classified_at) VALUES"
                        " (1, 'Leve', '2026-08-14T21:32:23');"))
                    && q.exec(QStringLiteral("PRAGMA user_version = 3;"));
                db.close();
            }
        }
        QSqlDatabase::removeDatabase(conexao);
        return ok;
    }

    static int escalar(const QString &sql)
    {
        QSqlQuery query(DatabaseManager::instance().getDatabase());
        if (!query.exec(sql) || !query.next())
            return -1;
        return query.value(0).toInt();
    }

    static QString texto(const QString &sql)
    {
        QSqlQuery query(DatabaseManager::instance().getDatabase());
        if (!query.exec(sql) || !query.next())
            return QString();
        return query.value(0).toString();
    }

    static Oil amostra(const QString &nome, const QString &tipo, const QString &status)
    {
        Oil oil;
        oil.setName(nome);
        oil.setType(tipo);
        oil.setStatus(status);
        oil.setCreatedAt(QDateTime::currentDateTime());
        return oil;
    }

    QString caminho(const QString &base)
    {
        return m_dir.filePath(QStringLiteral("%1_%2.db").arg(base).arg(m_contador));
    }

    QTemporaryDir m_dir;
    int m_contador = 0;
};

void TestOilDomain::init()
{
    QVERIFY2(m_dir.isValid(), "nao foi possivel criar o diretorio temporario");
    ++m_contador;
}

void TestOilDomain::cleanup()
{
    DatabaseManager::instance().close();
}

void TestOilDomain::isValidConfereDominioComCaixa()
{
    QVERIFY(amostra(QStringLiteral("A"), QStringLiteral("Óleo cru"), QStringLiteral("Fresco")).isValid());
    QVERIFY(amostra(QStringLiteral("A"), QStringLiteral("Derramado"), QStringLiteral("Biodegradado")).isValid());
    // Pendente e' dominio (31 amostras do TCC), so nao e' oferecido no cadastro.
    QVERIFY(amostra(QStringLiteral("A"), QStringLiteral("Derramado"), QStringLiteral("Pendente")).isValid());

    // Antes do fix, qualquer texto nao vazio passava.
    QVERIFY(!amostra(QStringLiteral("A"), QStringLiteral("Derramado (legado)"), QStringLiteral("Fresco")).isValid());
    QVERIFY(!amostra(QStringLiteral("A"), QStringLiteral("Óleo cru"), QStringLiteral("fresco")).isValid());
    QVERIFY(!amostra(QStringLiteral("A"), QStringLiteral("natural"), QStringLiteral("Fresco")).isValid());
    QVERIFY(!amostra(QStringLiteral("A"), QStringLiteral("Óleo cru"), QStringLiteral("Intemperizado")).isValid());
    QVERIFY(!amostra(QStringLiteral(" "), QStringLiteral("Óleo cru"), QStringLiteral("Fresco")).isValid());
}

void TestOilDomain::checkDoBancoRejeitaGravacaoDiretaPeloRepositorio()
{
    QVERIFY2(DatabaseManager::instance().initialize(caminho(QStringLiteral("check"))),
        qPrintable(DatabaseManager::instance().lastError()));

    OilRepository repositorio;

    Oil tipoInvalido = amostra(QStringLiteral("X-01"), QStringLiteral("Derramado (legado)"), QStringLiteral("Fresco"));
    QVERIFY2(!repositorio.saveOil(tipoInvalido), "CHECK nao barrou type fora do dominio");
    QVERIFY2(repositorio.lastError().contains(QStringLiteral("oils_type_domain")),
        qPrintable(repositorio.lastError()));

    Oil statusCaixa = amostra(QStringLiteral("X-02"), QStringLiteral("Óleo cru"), QStringLiteral("fresco"));
    QVERIFY2(!repositorio.saveOil(statusCaixa), "CHECK nao barrou status com caixa diferente");
    QVERIFY2(repositorio.lastError().contains(QStringLiteral("oils_status_domain")),
        qPrintable(repositorio.lastError()));
    QCOMPARE(escalar(QStringLiteral("SELECT COUNT(*) FROM oils;")), 0);

    // updateOil() de uma amostra valida pra um status invalido tambem para
    // no banco, e a linha fica como estava.
    Oil valida = amostra(QStringLiteral("X-03"), QStringLiteral("Derramado"), QStringLiteral("Pendente"));
    QVERIFY2(repositorio.saveOil(valida), qPrintable(repositorio.lastError()));
    valida.setStatus(QStringLiteral("Em analise"));
    QVERIFY2(!repositorio.updateOil(valida), "CHECK nao barrou updateOil com status fora do dominio");
    QCOMPARE(texto(QStringLiteral("SELECT status FROM oils WHERE id = %1;").arg(valida.id())),
        QStringLiteral("Pendente"));
}

void TestOilDomain::migracaoV3ParaV4PreservaFilhosESequencia()
{
    const QString banco = caminho(QStringLiteral("v3"));
    // Ids com buraco e sequencia acima do maior id: a amostra 7 foi excluida
    // e o 7 nunca pode voltar a ser emitido.
    QVERIFY(criarBancoV3(banco, QStringLiteral(
        "INSERT INTO oils (id, name, type, status) VALUES"
        " (1, 'TCC B01', 'Derramado', 'Pendente'), (2, 'Peters 04', 'Natural', 'Fresco'),"
        " (5, 'Peters 09', 'Natural', 'Biodegradado');")));
    {
        QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), QStringLiteral("seq"));
        db.setDatabaseName(banco);
        QVERIFY(db.open());
        QSqlQuery q(db);
        QVERIFY(q.exec(QStringLiteral("UPDATE sqlite_sequence SET seq = 7 WHERE name = 'oils';")));
        db.close();
    }
    QSqlDatabase::removeDatabase(QStringLiteral("seq"));

    QVERIFY2(DatabaseManager::instance().initialize(banco),
        qPrintable(DatabaseManager::instance().lastError()));

    QCOMPARE(escalar(QStringLiteral("PRAGMA user_version;")), DatabaseManager::kCurrentSchemaVersion);
    // foreign_keys voltou a ficar ligado depois da migracao.
    QCOMPARE(escalar(QStringLiteral("PRAGMA foreign_keys;")), 1);

    // Nenhum filho perdido no DROP/RENAME, nenhuma amostra alterada.
    QCOMPARE(escalar(QStringLiteral("SELECT COUNT(*) FROM oils;")), 3);
    QCOMPARE(texto(QStringLiteral("SELECT status FROM oils WHERE id = 1;")), QStringLiteral("Pendente"));
    QCOMPARE(escalar(QStringLiteral("SELECT COUNT(*) FROM compound_measurements WHERE oil_id = 1;")), 2);
    QCOMPARE(escalar(QStringLiteral("SELECT COUNT(*) FROM oil_ratios WHERE oil_id = 1;")), 1);
    QCOMPARE(escalar(QStringLiteral("SELECT COUNT(*) FROM oil_classifications WHERE oil_id = 1;")), 1);

    // O CHECK esta no DDL da tabela reconstruida.
    const QString ddl = texto(QStringLiteral("SELECT sql FROM sqlite_master WHERE type = 'table' AND name = 'oils';"));
    QVERIFY2(ddl.contains(QStringLiteral("oils_type_domain")) && ddl.contains(QStringLiteral("oils_status_domain")),
        qPrintable(ddl));

    // AUTOINCREMENT preservado: proxima amostra e' 8, nao 6.
    OilRepository repositorio;
    Oil nova = amostra(QStringLiteral("Nova"), QStringLiteral("Óleo cru"), QStringLiteral("Fresco"));
    QVERIFY2(repositorio.saveOil(nova), qPrintable(repositorio.lastError()));
    QCOMPARE(nova.id(), 8);

    // E a cascata continua valendo na tabela nova (FK dos filhos aponta pra oils).
    QVERIFY2(repositorio.deleteOil(1), qPrintable(repositorio.lastError()));
    QCOMPARE(escalar(QStringLiteral("SELECT COUNT(*) FROM compound_measurements;")), 0);
    QCOMPARE(escalar(QStringLiteral("SELECT COUNT(*) FROM oil_ratios;")), 0);
    QCOMPARE(escalar(QStringLiteral("SELECT COUNT(*) FROM oil_classifications;")), 0);
}

void TestOilDomain::migracaoV3ParaV4RecusaAmostraForaDoDominio()
{
    const QString banco = caminho(QStringLiteral("v3_invalido"));
    QVERIFY(criarBancoV3(banco, QStringLiteral(
        "INSERT INTO oils (id, name, type, status) VALUES"
        " (1, 'Lab externo 01', 'Derramado', 'fresco'), (2, 'Peters 04', 'Natural', 'Fresco'),"
        " (3, 'Lab externo 02', 'Crude', 'Pendente');")));

    QVERIFY2(!DatabaseManager::instance().initialize(banco), "migracao aceitou amostra fora do dominio");
    const QString erro = DatabaseManager::instance().lastError();
    QVERIFY2(erro.contains(QStringLiteral("Lab externo 01")) && erro.contains(QStringLiteral("\"fresco\""))
            && erro.contains(QStringLiteral("Lab externo 02")) && erro.contains(QStringLiteral("\"Crude\""))
            && !erro.contains(QStringLiteral("Peters 04")),
        qPrintable(erro));

    // Nada escolhido automaticamente: banco intocado, ainda v3, sem CHECK.
    const QString conexao = QStringLiteral("apos_recusa");
    {
        QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), conexao);
        db.setDatabaseName(banco);
        QVERIFY(db.open());
        QSqlQuery q(db);
        QVERIFY(q.exec(QStringLiteral("PRAGMA user_version;")) && q.next());
        QCOMPARE(q.value(0).toInt(), 3);
        QVERIFY(q.exec(QStringLiteral("SELECT status FROM oils WHERE id = 1;")) && q.next());
        QCOMPARE(q.value(0).toString(), QStringLiteral("fresco"));
        QVERIFY(q.exec(QStringLiteral("SELECT type FROM oils WHERE id = 3;")) && q.next());
        QCOMPARE(q.value(0).toString(), QStringLiteral("Crude"));
        QVERIFY(q.exec(QStringLiteral("SELECT COUNT(*) FROM compound_measurements;")) && q.next());
        QCOMPARE(q.value(0).toInt(), 2);
        q.finish();
        db.close();
    }
    QSqlDatabase::removeDatabase(conexao);
}

void TestOilDomain::mergeRecusaAmostraForaDoDominioSemCopiarNada()
{
    const QString externo = caminho(QStringLiteral("externo"));
    QVERIFY(criarBancoV3(externo, QStringLiteral(
        "INSERT INTO oils (id, name, type, status) VALUES"
        " (1, 'Lab externo valida', 'Natural', 'Fresco'),"
        " (2, 'Lab externo convencao propria', 'Spilled', 'Weathered');")));

    QVERIFY2(DatabaseManager::instance().initialize(caminho(QStringLiteral("atual"))),
        qPrintable(DatabaseManager::instance().lastError()));

    MergeService merge;

    // Valida + invalida: recusa tudo, nada copiado.
    MergeResult recusado = merge.mergeOils(externo, {1, 2});
    QCOMPARE(recusado.mergedCount, 0);
    const QString erro = merge.lastError();
    QVERIFY2(erro.contains(QStringLiteral("Lab externo convencao propria"))
            && erro.contains(QStringLiteral("\"Spilled\"")) && erro.contains(QStringLiteral("\"Weathered\""))
            && !erro.contains(QStringLiteral("Lab externo valida")),
        qPrintable(erro));
    QCOMPARE(escalar(QStringLiteral("SELECT COUNT(*) FROM oils;")), 0);
    QCOMPARE(escalar(QStringLiteral("SELECT COUNT(*) FROM compound_measurements;")), 0);

    // So a valida: passa, com a cascata.
    MergeResult aceito = merge.mergeOils(externo, {1});
    QVERIFY2(merge.lastError().isEmpty(), qPrintable(merge.lastError()));
    QCOMPARE(aceito.mergedCount, 1);
    QCOMPARE(escalar(QStringLiteral("SELECT COUNT(*) FROM oils;")), 1);
    QCOMPARE(escalar(QStringLiteral("SELECT COUNT(*) FROM compound_measurements;")), 2);
}

QTEST_GUILESS_MAIN(TestOilDomain)

#include "tst_OilDomain.moc"
