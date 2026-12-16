// Regressao do achado C1 da auditoria: editar os dados de uma amostra
// apagava os cromatogramas de FID e MS gravados no banco.
//
// Causa: AddOilDialog::buildOilFromForm() monta um Oil novo so com os
// campos do formulario, e os cromatogramas nao estao nele (ficam no
// GeochemistryTableWidget, decisao de arquitetura). OilRepository::
// updateOil() regrava as 14 colunas sem excecao, entao esse objeto
// "magro" zerava fid_image/ms_image. A correcao restaura os dois BLOBs
// em AddOilDialog::onSaveClicked(), ao lado do id/createdAt que ja eram
// restaurados.
//
// Este teste roda sem interface e sem Qt Widgets - exercita a fronteira
// de persistencia onde o dado era perdido (OilRepository + banco real em
// arquivo temporario) e verifica os tamanhos direto no SQLite, nao pela
// volta do proprio repositorio.

#include "DatabaseManager.h"
#include "Oil.h"
#include "OilRepository.h"

#include <QByteArray>
#include <QDateTime>
#include <QSqlQuery>
#include <QString>
#include <QTemporaryDir>
#include <QVariant>
#include <QtTest>

class TestOilChromatogramPersistence : public QObject
{
    Q_OBJECT

private slots:
    void init();
    void cleanup();

    void edicaoDeMetadadosPreservaCromatogramas();
    void updateSemRestaurarApagaOsCromatogramas();
    void amostraSemCromatogramaContinuaVazia();

private:
    // Conteudo dos BLOBs: so precisa ser reconhecivel por tamanho, nao
    // e' imagem de verdade (o repositorio trata como bytes opacos).
    static QByteArray blobFalso(char preenchimento, int tamanho)
    {
        return QByteArray(tamanho, preenchimento);
    }

    // Amostra base ja com os dois cromatogramas anexados.
    static Oil amostraComCromatogramas(const QByteArray &fid, const QByteArray &ms)
    {
        Oil oil;
        oil.setName(QStringLiteral("Amostra Campo A-17"));
        oil.setCountry(QStringLiteral("Brasil"));
        oil.setBasin(QStringLiteral("Campos"));
        oil.setType(QStringLiteral("Óleo cru"));
        oil.setStatus(QStringLiteral("Fresco"));
        oil.setDiscoveryYear(1998);
        oil.setApiGravity(28.4);
        oil.setCreatedAt(QDateTime::currentDateTime());
        oil.setFidImage(fid);
        oil.setMsImage(ms);
        return oil;
    }

    // O que AddOilDialog::buildOilFromForm() devolve: objeto novo, so os
    // campos do formulario, sem id/createdAt e SEM os cromatogramas.
    // Reproduzido aqui com o status alterado, que e' a "edicao".
    static Oil comoSaiDoFormulario()
    {
        Oil oil;
        oil.setName(QStringLiteral("Amostra Campo A-17"));
        oil.setCountry(QStringLiteral("Brasil"));
        oil.setBasin(QStringLiteral("Campos"));
        oil.setType(QStringLiteral("Óleo cru"));
        oil.setStatus(QStringLiteral("Biodegradado")); // o campo editado
        oil.setDiscoveryYear(1998);
        oil.setApiGravity(28.4);
        return oil;
    }

    // Tamanho do BLOB direto no banco. length() de NULL devolve NULL, que
    // vira 0 no toLongLong() - mesmo resultado de um BLOB vazio, que e'
    // exatamente o que interessa distinguir de "tamanho original".
    static qint64 tamanhoNoBanco(int oilId, const QString &coluna)
    {
        QSqlQuery query(DatabaseManager::instance().getDatabase());
        query.prepare(QStringLiteral("SELECT length(%1) FROM oils WHERE id = :id").arg(coluna));
        query.bindValue(QStringLiteral(":id"), oilId);
        if (!query.exec() || !query.next())
            return -1;
        return query.value(0).toLongLong();
    }

    static QString statusNoBanco(int oilId)
    {
        QSqlQuery query(DatabaseManager::instance().getDatabase());
        query.prepare(QStringLiteral("SELECT status FROM oils WHERE id = :id"));
        query.bindValue(QStringLiteral(":id"), oilId);
        if (!query.exec() || !query.next())
            return QString();
        return query.value(0).toString();
    }

    QTemporaryDir m_dir;
    int m_contador = 0;
};

void TestOilChromatogramPersistence::init()
{
    QVERIFY2(m_dir.isValid(), "nao foi possivel criar o diretorio temporario");
    // Um arquivo por teste - DatabaseManager e' singleton, entao o estado
    // nao pode vazar de um caso para o seguinte.
    const QString caminho = m_dir.filePath(QStringLiteral("bdlgqf_%1.db").arg(++m_contador));
    QVERIFY2(DatabaseManager::instance().initialize(caminho),
        qPrintable(DatabaseManager::instance().lastError()));
}

void TestOilChromatogramPersistence::cleanup()
{
    DatabaseManager::instance().close();
}

// O caso do achado C1, com a correcao aplicada: salvar amostra com
// cromatograma, editar um campo qualquer, os dois BLOBs continuam com o
// tamanho original.
void TestOilChromatogramPersistence::edicaoDeMetadadosPreservaCromatogramas()
{
    const QByteArray fid = blobFalso('\x01', 4096);
    const QByteArray ms = blobFalso('\x02', 2048);

    OilRepository repositorio;
    Oil original = amostraComCromatogramas(fid, ms);
    QVERIFY2(repositorio.saveOil(original), qPrintable(repositorio.lastError()));

    const int id = original.id();
    QVERIFY(id > 0);
    QCOMPARE(tamanhoNoBanco(id, QStringLiteral("fid_image")), static_cast<qint64>(fid.size()));
    QCOMPARE(tamanhoNoBanco(id, QStringLiteral("ms_image")), static_cast<qint64>(ms.size()));

    Oil editada = comoSaiDoFormulario();

    // Restauracao feita por AddOilDialog::onSaveClicked() antes do
    // updateOil() - id e createdAt ja existiam; os dois setImage sao a
    // correcao de C1.
    editada.setId(id);
    editada.setCreatedAt(original.createdAt());
    editada.setFidImage(original.fidImage());
    editada.setMsImage(original.msImage());

    QVERIFY2(repositorio.updateOil(editada), qPrintable(repositorio.lastError()));

    QCOMPARE(tamanhoNoBanco(id, QStringLiteral("fid_image")), static_cast<qint64>(fid.size()));
    QCOMPARE(tamanhoNoBanco(id, QStringLiteral("ms_image")), static_cast<qint64>(ms.size()));
    QVERIFY(tamanhoNoBanco(id, QStringLiteral("fid_image")) > 0);
    QVERIFY(tamanhoNoBanco(id, QStringLiteral("ms_image")) > 0);

    // E a edicao pedida realmente foi gravada.
    QCOMPARE(statusNoBanco(id), QStringLiteral("Biodegradado"));
}

// Testemunha do bug: sem a restauracao, o mesmo fluxo zera os dois BLOBs.
// Fixa o contrato de OilRepository::updateOil() (grava as 14 colunas como
// vierem no objeto), que e' o motivo de a restauracao ser obrigatoria em
// quem chama. Se alguem "corrigir" C1 dentro do repositorio, este caso
// avisa que o contrato mudou.
void TestOilChromatogramPersistence::updateSemRestaurarApagaOsCromatogramas()
{
    const QByteArray fid = blobFalso('\x01', 4096);
    const QByteArray ms = blobFalso('\x02', 2048);

    OilRepository repositorio;
    Oil original = amostraComCromatogramas(fid, ms);
    QVERIFY2(repositorio.saveOil(original), qPrintable(repositorio.lastError()));
    const int id = original.id();

    Oil editada = comoSaiDoFormulario();
    editada.setId(id);
    editada.setCreatedAt(original.createdAt());
    // De proposito: sem setFidImage/setMsImage.

    QVERIFY2(repositorio.updateOil(editada), qPrintable(repositorio.lastError()));

    QCOMPARE(tamanhoNoBanco(id, QStringLiteral("fid_image")), static_cast<qint64>(0));
    QCOMPARE(tamanhoNoBanco(id, QStringLiteral("ms_image")), static_cast<qint64>(0));
}

// A correcao preserva o que existia, nao inventa dado: amostra que nunca
// recebeu cromatograma continua com os dois campos vazios depois da
// edicao.
void TestOilChromatogramPersistence::amostraSemCromatogramaContinuaVazia()
{
    OilRepository repositorio;
    Oil original = amostraComCromatogramas(QByteArray(), QByteArray());
    QVERIFY2(repositorio.saveOil(original), qPrintable(repositorio.lastError()));
    const int id = original.id();

    Oil editada = comoSaiDoFormulario();
    editada.setId(id);
    editada.setCreatedAt(original.createdAt());
    editada.setFidImage(original.fidImage());
    editada.setMsImage(original.msImage());

    QVERIFY2(repositorio.updateOil(editada), qPrintable(repositorio.lastError()));

    QCOMPARE(tamanhoNoBanco(id, QStringLiteral("fid_image")), static_cast<qint64>(0));
    QCOMPARE(tamanhoNoBanco(id, QStringLiteral("ms_image")), static_cast<qint64>(0));
    QCOMPARE(statusNoBanco(id), QStringLiteral("Biodegradado"));
}

// GUILESS: QCoreApplication, sem QApplication/Widgets - o teste nao toca
// na camada de interface.
QTEST_GUILESS_MAIN(TestOilChromatogramPersistence)

#include "tst_OilChromatogramPersistence.moc"
