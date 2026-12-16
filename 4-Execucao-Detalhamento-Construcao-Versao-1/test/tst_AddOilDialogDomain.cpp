// Regressao do achado C2 da auditoria no nivel do dialogo: QComboBox nao
// editavel ignora setCurrentText() com texto fora da lista e fica no item
// 0, entao abrir uma amostra com tipo/status fora da lista e salvar sem
// mexer gravava "Natural"/"Fresco" no lugar do valor real. O fix anterior
// so cobria status "Pendente".
//
// Com o CHECK do schema v4 um valor fora do dominio nao chega mais do banco
// - por isso o caso legado usa um Oil em memoria cujo type/status diverge
// da linha gravada (a linha e' Derramado/Biodegradado, justamente pra que
// uma regressao, que gravaria Natural/Fresco, apareca como mudanca).
//
// Precisa de Qt Widgets; main() forca a plataforma offscreen.

#include "AddOilDialog.h"
#include "DatabaseManager.h"
#include "Oil.h"
#include "OilRepository.h"
#include "OilService.h"

#include <QApplication>
#include <QComboBox>
#include <QDateTime>
#include <QDialogButtonBox>
#include <QMessageBox>
#include <QPushButton>
#include <QSqlQuery>
#include <QString>
#include <QTemporaryDir>
#include <QTimer>
#include <QVariant>
#include <QtTest>

#include <memory>

class TestAddOilDialogDomain : public QObject
{
    Q_OBJECT

private slots:
    void init();
    void cleanup();

    void valorLegadoAparecePreservadoENaoESalvoComoPrimeiroItem();
    void pendenteDoBancoSobreviveASalvarSemMexer();
    void cadastroNovoNaoOferecePendente();

private:
    // Identifica os combos pelo conteudo, nao pela ordem nem pelo rotulo.
    static QComboBox *comboCom(QWidget *dialogo, const QString &item)
    {
        const QList<QComboBox *> combos = dialogo->findChildren<QComboBox *>();
        for (QComboBox *combo : combos) {
            if (combo->findText(item) >= 0)
                return combo;
        }
        return nullptr;
    }

    static QString colunaNoBanco(int oilId, const QString &coluna)
    {
        QSqlQuery query(DatabaseManager::instance().getDatabase());
        query.prepare(QStringLiteral("SELECT %1 FROM oils WHERE id = :id").arg(coluna));
        query.bindValue(QStringLiteral(":id"), oilId);
        if (!query.exec() || !query.next())
            return QString();
        return query.value(0).toString();
    }

    // Clica Salvar; se abrir QMessageBox, guarda o titulo e fecha. Poll
    // curto em vez de watchdog longo - o aviso e' o caminho esperado aqui.
    static QString salvarCapturandoAviso(AddOilDialog &dialogo)
    {
        QString titulo;
        QTimer poll;
        poll.setInterval(20);
        QObject::connect(&poll, &QTimer::timeout, [&titulo] {
            if (auto *box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget())) {
                titulo = box->windowTitle();
                box->close();
            }
        });
        poll.start();
        dialogo.findChild<QDialogButtonBox *>()->button(QDialogButtonBox::Save)->click();
        poll.stop();
        return titulo;
    }

    static int gravar(OilService &servico, const QString &tipo, const QString &status)
    {
        Oil oil;
        oil.setName(QStringLiteral("Amostra Campo A-17"));
        oil.setType(tipo);
        oil.setStatus(status);
        oil.setCreatedAt(QDateTime::currentDateTime());
        return servico.addOil(oil) ? oil.id() : -1;
    }

    QTemporaryDir m_dir;
    int m_contador = 0;
};

void TestAddOilDialogDomain::init()
{
    QVERIFY2(m_dir.isValid(), "nao foi possivel criar o diretorio temporario");
    const QString caminho = m_dir.filePath(QStringLiteral("bdlgqf_dominio_%1.db").arg(++m_contador));
    QVERIFY2(DatabaseManager::instance().initialize(caminho),
        qPrintable(DatabaseManager::instance().lastError()));
}

void TestAddOilDialogDomain::cleanup()
{
    DatabaseManager::instance().close();
}

void TestAddOilDialogDomain::valorLegadoAparecePreservadoENaoESalvoComoPrimeiroItem()
{
    OilRepository repositorio;
    OilService servico(&repositorio);
    const int id = gravar(servico, QStringLiteral("Derramado"), QStringLiteral("Biodegradado"));
    QVERIFY2(id > 0, qPrintable(servico.lastError()));

    auto legado = std::make_shared<Oil>(*servico.getOilById(id));
    legado->setType(QStringLiteral("Derramado (legado)"));
    legado->setStatus(QStringLiteral("fresco"));

    AddOilDialog dialogo(&servico, legado);

    QComboBox *tipo = comboCom(&dialogo, QStringLiteral("Óleo cru"));
    QComboBox *status = comboCom(&dialogo, QStringLiteral("Biodegradado"));
    QVERIFY(tipo != nullptr && status != nullptr);

    // Na tela: o valor real, nao o item 0.
    QCOMPARE(tipo->currentText(), QStringLiteral("Derramado (legado)"));
    QCOMPARE(status->currentText(), QStringLiteral("fresco"));

    // Salvar sem mexer: recusa com aviso, dialogo nao aceito, banco intacto
    // (a regressao gravaria Natural/Fresco aqui).
    const QString aviso = salvarCapturandoAviso(dialogo);
    QVERIFY2(!aviso.isEmpty(), "Salvar nao avisou sobre valor fora do dominio");
    QVERIFY(dialogo.result() != QDialog::Accepted);
    QCOMPARE(colunaNoBanco(id, QStringLiteral("type")), QStringLiteral("Derramado"));
    QCOMPARE(colunaNoBanco(id, QStringLiteral("status")), QStringLiteral("Biodegradado"));

    // Escolhendo valores validos explicitamente, salva.
    tipo->setCurrentText(QStringLiteral("Derramado"));
    status->setCurrentText(QStringLiteral("Fresco"));
    QVERIFY(salvarCapturandoAviso(dialogo).isEmpty());
    QCOMPARE(dialogo.result(), static_cast<int>(QDialog::Accepted));
    QCOMPARE(colunaNoBanco(id, QStringLiteral("status")), QStringLiteral("Fresco"));
}

void TestAddOilDialogDomain::pendenteDoBancoSobreviveASalvarSemMexer()
{
    OilRepository repositorio;
    OilService servico(&repositorio);
    const int id = gravar(servico, QStringLiteral("Derramado"), Oil::pendingStatus());
    QVERIFY2(id > 0, qPrintable(servico.lastError()));

    AddOilDialog dialogo(&servico, servico.getOilById(id));
    QComboBox *tipo = comboCom(&dialogo, QStringLiteral("Óleo cru"));
    QComboBox *status = comboCom(&dialogo, QStringLiteral("Biodegradado"));
    QVERIFY(tipo != nullptr && status != nullptr);
    QCOMPARE(tipo->currentText(), QStringLiteral("Derramado"));
    QCOMPARE(status->currentText(), QStringLiteral("Pendente"));

    QVERIFY(salvarCapturandoAviso(dialogo).isEmpty());
    QCOMPARE(dialogo.result(), static_cast<int>(QDialog::Accepted));
    QCOMPARE(colunaNoBanco(id, QStringLiteral("type")), QStringLiteral("Derramado"));
    QCOMPARE(colunaNoBanco(id, QStringLiteral("status")), QStringLiteral("Pendente"));
}

void TestAddOilDialogDomain::cadastroNovoNaoOferecePendente()
{
    OilRepository repositorio;
    OilService servico(&repositorio);
    AddOilDialog dialogo(&servico);

    QComboBox *tipo = comboCom(&dialogo, QStringLiteral("Óleo cru"));
    QComboBox *status = comboCom(&dialogo, QStringLiteral("Biodegradado"));
    QVERIFY(tipo != nullptr && status != nullptr);
    QCOMPARE(tipo->count(), Oil::validTypes().size());
    QCOMPARE(status->findText(Oil::pendingStatus()), -1);
    QCOMPARE(status->count(), Oil::validStatuses().size() - 1);
}

int main(int argc, char *argv[])
{
    if (qEnvironmentVariableIsEmpty("QT_QPA_PLATFORM"))
        qputenv("QT_QPA_PLATFORM", "offscreen");

    QApplication app(argc, argv);
    TestAddOilDialogDomain testCase;
    return QTest::qExec(&testCase, argc, argv);
}

#include "tst_AddOilDialogDomain.moc"
