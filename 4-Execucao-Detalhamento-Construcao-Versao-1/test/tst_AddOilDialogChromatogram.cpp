// Regressao do achado C1 da auditoria, no nivel do dialogo de verdade.
//
// Complementa tst_OilChromatogramPersistence.cpp: aquele fixa o contrato
// de OilRepository::updateOil() sem tocar na interface, mas nao exercita
// AddOilDialog::onSaveClicked(), que e' onde a correcao mora - reverter o
// fix deixava aquele teste passando. Este abre o AddOilDialog real em
// modo edicao, altera um campo e dispara o botao Salvar pelo
// QDialogButtonBox, entao reverter as duas linhas de onSaveClicked() faz
// este caso falhar.
//
// Precisa de Qt Widgets, mas nao de servidor grafico: main() forca a
// plataforma offscreen quando nenhuma foi definida, para rodar igual no
// CI e na maquina de desenvolvimento.

#include "AddOilDialog.h"
#include "DatabaseManager.h"
#include "Oil.h"
#include "OilRepository.h"
#include "OilService.h"

#include <QApplication>
#include <QByteArray>
#include <QComboBox>
#include <QDateTime>
#include <QDialogButtonBox>
#include <QPushButton>
#include <QSqlQuery>
#include <QString>
#include <QTemporaryDir>
#include <QTimer>
#include <QVariant>
#include <QtTest>

#include <memory>

class TestAddOilDialogChromatogram : public QObject
{
    Q_OBJECT

private slots:
    void init();
    void cleanup();

    void salvarEdicaoNoDialogoPreservaCromatogramas();

private:
    static QByteArray blobFalso(char preenchimento, int tamanho)
    {
        return QByteArray(tamanho, preenchimento);
    }

    // Tamanho do BLOB direto no banco - length() de NULL vira 0 no
    // toLongLong(), mesmo resultado de BLOB vazio, que e' exatamente o
    // que interessa distinguir do tamanho original.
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

    // O combo de Status e' o que tem "Fresco" entre os itens - identifica
    // pelo conteudo, nao pela ordem de construcao nem pelo rotulo
    // traduzido.
    static QComboBox *comboDeStatus(QWidget *dialogo)
    {
        const QList<QComboBox *> combos = dialogo->findChildren<QComboBox *>();
        for (QComboBox *combo : combos) {
            for (int i = 0; i < combo->count(); ++i) {
                if (combo->itemText(i) == QStringLiteral("Fresco"))
                    return combo;
            }
        }
        return nullptr;
    }

    QTemporaryDir m_dir;
    int m_contador = 0;
};

void TestAddOilDialogChromatogram::init()
{
    QVERIFY2(m_dir.isValid(), "nao foi possivel criar o diretorio temporario");
    const QString caminho = m_dir.filePath(QStringLiteral("bdlgqf_dlg_%1.db").arg(++m_contador));
    QVERIFY2(DatabaseManager::instance().initialize(caminho),
        qPrintable(DatabaseManager::instance().lastError()));
}

void TestAddOilDialogChromatogram::cleanup()
{
    DatabaseManager::instance().close();
}

void TestAddOilDialogChromatogram::salvarEdicaoNoDialogoPreservaCromatogramas()
{
    const QByteArray fid = blobFalso('\x01', 4096);
    const QByteArray ms = blobFalso('\x02', 2048);

    OilRepository repositorio;
    OilService servico(&repositorio);

    Oil original;
    original.setName(QStringLiteral("Amostra Campo A-17"));
    original.setCountry(QStringLiteral("Brasil"));
    original.setBasin(QStringLiteral("Campos"));
    original.setType(QStringLiteral("Óleo cru"));
    original.setStatus(QStringLiteral("Fresco"));
    original.setDiscoveryYear(1998);
    original.setApiGravity(28.4);
    original.setCreatedAt(QDateTime::currentDateTime());
    original.setFidImage(fid);
    original.setMsImage(ms);

    QVERIFY2(servico.addOil(original), qPrintable(servico.lastError()));
    const int id = original.id();
    QVERIFY(id > 0);
    QCOMPARE(tamanhoNoBanco(id, QStringLiteral("fid_image")), static_cast<qint64>(fid.size()));
    QCOMPARE(tamanhoNoBanco(id, QStringLiteral("ms_image")), static_cast<qint64>(ms.size()));

    // Mesmo caminho da interface real: a amostra a editar vem do cache do
    // OilService como shared_ptr, nao de um Oil montado a mao.
    const std::shared_ptr<Oil> aEditar = servico.getOilById(id);
    QVERIFY(aEditar != nullptr);
    QCOMPARE(aEditar->fidImage().size(), fid.size());

    AddOilDialog dialogo(&servico, aEditar);

    // Rede de seguranca: onSaveClicked() abre QMessageBox modal quando
    // falha, e isso roda num event loop proprio. Sem o watchdog, uma
    // regressao viraria teste travado em vez de teste vermelho.
    QTimer watchdog;
    watchdog.setSingleShot(true);
    connect(&watchdog, &QTimer::timeout, [] {
        if (QWidget *modal = QApplication::activeModalWidget())
            modal->close();
    });
    watchdog.start(3000);

    // A edicao: troca o status pelo combo, como o usuario faria.
    QComboBox *status = comboDeStatus(&dialogo);
    QVERIFY2(status != nullptr, "combo de Status nao encontrado no dialogo");
    status->setCurrentText(QStringLiteral("Biodegradado"));
    QCOMPARE(status->currentText(), QStringLiteral("Biodegradado"));

    // Dispara o Salvar de verdade (QDialogButtonBox::accepted ->
    // AddOilDialog::onSaveClicked), sem depender do texto do botao.
    auto *botoes = dialogo.findChild<QDialogButtonBox *>();
    QVERIFY2(botoes != nullptr, "QDialogButtonBox nao encontrado no dialogo");
    QPushButton *salvar = botoes->button(QDialogButtonBox::Save);
    QVERIFY2(salvar != nullptr, "botao Salvar nao encontrado");
    salvar->click();

    watchdog.stop();

    // onSaveClicked() so chama accept() no caminho de sucesso - se tivesse
    // caido no QMessageBox de erro, o dialogo nao estaria aceito.
    QCOMPARE(dialogo.result(), static_cast<int>(QDialog::Accepted));

    // O ponto do teste: a edicao foi gravada E os cromatogramas
    // sobreviveram com o tamanho original.
    QCOMPARE(statusNoBanco(id), QStringLiteral("Biodegradado"));
    QCOMPARE(tamanhoNoBanco(id, QStringLiteral("fid_image")), static_cast<qint64>(fid.size()));
    QCOMPARE(tamanhoNoBanco(id, QStringLiteral("ms_image")), static_cast<qint64>(ms.size()));
    QVERIFY(tamanhoNoBanco(id, QStringLiteral("fid_image")) > 0);
    QVERIFY(tamanhoNoBanco(id, QStringLiteral("ms_image")) > 0);
}

// QTEST_MAIN criaria a QApplication sem chance de ajustar a plataforma
// antes - por isso o main() escrito a mao.
int main(int argc, char *argv[])
{
    if (qEnvironmentVariableIsEmpty("QT_QPA_PLATFORM"))
        qputenv("QT_QPA_PLATFORM", "offscreen");

    QApplication app(argc, argv);
    TestAddOilDialogChromatogram testCase;
    return QTest::qExec(&testCase, argc, argv);
}

#include "tst_AddOilDialogChromatogram.moc"
