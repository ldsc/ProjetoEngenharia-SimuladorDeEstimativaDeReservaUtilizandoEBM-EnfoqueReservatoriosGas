// Regressao do achado C5 da auditoria: cada mutacao de amostra
// (addOil/updateOil/deleteOil) emite OilService::oilsChanged(), que chama
// MainWindow::refreshAllTabs(); cada um dos nove refresh() comecava com o
// proprio OilService::refreshCache(), e getAllOils() traz os BLOBs de
// FID/MS de toda amostra - nove leituras completas do banco por edicao
// (dez, pela Biblioteca, que ainda chama refresh() de novo ao fechar o
// dialogo).
//
// Mede o trabalho de verdade, nao a chamada: conta quantas vezes o SELECT
// completo de OilRepository::getAllOils() roda no SQLite (sqlite3_trace_v2
// no handle da propria conexao do Qt), com a MainWindow real e as nove abas,
// disparando cadastro/edicao/exclusao pelos mesmos botoes e sinais da
// Biblioteca que o usuario usa. refreshCache() e' o unico chamador de
// getAllOils(), entao a contagem e' a de recargas.
//
// Tempo de edicao (opcional, fora do ctest): BDLGQF_C5_DB=<banco.db>
// [BDLGQF_C5_BLOB_KB=<kB por imagem>] ./tst_SingleCacheReload tempoDeEdicao
// - trabalha numa copia, nunca no arquivo informado.
//
// So Unix: precisa da mesma libsqlite3 que o driver QSQLITE carrega (no
// Windows o Qt embute a sua) - test/CMakeLists.txt so cria o alvo se achar
// a biblioteca, e o teste pula (QSKIP) se o trace nao enxergar as consultas.

#include "AddOilDialog.h"
#include "OilSheetDialog.h"
#include "DashboardWidget.h"
#include "DatabaseManager.h"
#include "MainWindow.h"
#include "Oil.h"
#include "OilLibraryWidget.h"
#include "OilRepository.h"

#include <QApplication>
#include <QDateTime>
#include <QDialogButtonBox>
#include <QElapsedTimer>
#include <QFile>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSqlDriver>
#include <QSqlQuery>
#include <QTabWidget>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QTimer>
#include <QVariant>
#include <QtTest>

#include <functional>

extern "C" {
struct sqlite3;
int sqlite3_trace_v2(sqlite3 *db, unsigned mask,
    int (*callback)(unsigned type, void *context, void *p, void *x), void *context);
}

namespace {
const unsigned kSqliteTraceStmt = 0x01;
const int kAmostras = 12;
const int kBlobKbPadrao = 256;

struct ContadorDeConsultas
{
    int recargasCompletas = 0;
};

int aoExecutarConsulta(unsigned type, void *context, void *, void *x)
{
    if (type != kSqliteTraceStmt || !x)
        return 0;
    const QByteArray sql(static_cast<const char *>(x));
    // SQL de OilRepository::getAllOils(): lista completa de colunas (com os
    // BLOBs) e sem WHERE.
    if (sql.contains("fid_image") && sql.contains("FROM oils ORDER BY name") && !sql.contains("WHERE"))
        ++static_cast<ContadorDeConsultas *>(context)->recargasCompletas;
    return 0;
}

// Liga/desliga o trace na conexao atual do DatabaseManager.
bool instalarTrace(ContadorDeConsultas *contador)
{
    const QVariant handle = DatabaseManager::instance().getDatabase().driver()->handle();
    if (!handle.isValid() || qstrcmp(handle.typeName(), "sqlite3*") != 0)
        return false;
    sqlite3 *db = *static_cast<sqlite3 *const *>(handle.data());
    return db && sqlite3_trace_v2(db, contador ? kSqliteTraceStmt : 0,
                     contador ? aoExecutarConsulta : nullptr, contador) == 0;
}

// Responde o proximo dialogo modal que abrir (ficha da amostra/QMessageBox)
// enquanto a acao roda - exec() tem event loop proprio.
void comDialogoRespondido(const std::function<void(QWidget *)> &responder, const std::function<void()> &acao)
{
    QTimer poll;
    poll.setInterval(10);
    QObject::connect(&poll, &QTimer::timeout, [&responder] {
        if (QWidget *modal = QApplication::activeModalWidget())
            responder(modal);
    });
    poll.start();
    acao();
    poll.stop();
}

// A Biblioteca abre a ficha da amostra (OilSheetDialog), com o formulario
// (AddOilDialog) embutido na aba Ficha: preenche, "Salvar ficha", fecha.
void preencherNomeESalvar(QWidget *modal, const QString &nome)
{
    auto *ficha = qobject_cast<OilSheetDialog *>(modal);
    if (!ficha)
        return;
    ficha->findChild<AddOilDialog *>()->findChild<QLineEdit *>()->setText(nome); // 1o QLineEdit e' o Nome
    for (QPushButton *botao : ficha->findChildren<QPushButton *>())
        if (botao->text() == QStringLiteral("Salvar ficha"))
            botao->click();
    ficha->accept();
}

int blobKb()
{
    bool ok = false;
    const int kb = qEnvironmentVariableIntValue("BDLGQF_C5_BLOB_KB", &ok);
    return ok ? kb : kBlobKbPadrao;
}
}

class TestSingleCacheReload : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void init();
    void cleanup();

    void editarAmostraRecarregaOCacheUmaVez();
    void cadastrarAmostraRecarregaOCacheUmaVez();
    void excluirAmostraRecarregaOCacheUmaVez();
    void trocarParaODashboardNaoRecarregaOCache();
    void tempoDeEdicao();

private:
    // Biblioteca = tabela + painel de ficha: linhas contam amostras; Editar/
    // Excluir agem sobre a linha selecionada (clicados como o usuario faz).
    static int linhas(MainWindow &janela)
    {
        return janela.findChild<OilLibraryWidget *>()->findChild<QTableWidget *>()->rowCount();
    }

    static void acionar(MainWindow &janela, int oilId, const QString &botao)
    {
        auto *biblioteca = janela.findChild<OilLibraryWidget *>();
        auto *tabela = biblioteca->findChild<QTableWidget *>();
        for (int r = 0; r < tabela->rowCount(); ++r) {
            if (tabela->item(r, 0)->data(Qt::UserRole).toInt() == oilId) {
                tabela->selectRow(r);
                break;
            }
        }
        for (auto *b : biblioteca->findChildren<QPushButton *>())
            if (b->text() == botao) {
                b->click();
                return;
            }
        QFAIL("botao nao encontrado");
    }

    static int escalar(const QString &sql)
    {
        QSqlQuery query(DatabaseManager::instance().getDatabase());
        return query.exec(sql) && query.next() ? query.value(0).toInt() : -1;
    }

    QTemporaryDir m_dir;
    int m_contador = 0;
};

void TestSingleCacheReload::initTestCase()
{
    // QSettings isolado - MainWindow le preferencias, nao pode mexer nas do usuario.
    QCoreApplication::setOrganizationName(QStringLiteral("LENEP-UENF-teste"));
    QCoreApplication::setApplicationName(QStringLiteral("BDLGQF-tst-C5"));
    QVERIFY(m_dir.isValid());
}

void TestSingleCacheReload::init()
{
    const QString caminho = m_dir.filePath(QStringLiteral("c5_%1.db").arg(++m_contador));
    QVERIFY2(DatabaseManager::instance().initialize(caminho), qPrintable(DatabaseManager::instance().lastError()));

    OilRepository repositorio;
    const QByteArray imagem(blobKb() * 1024, '\x7f');
    for (int i = 0; i < kAmostras; ++i) {
        Oil oil;
        oil.setName(QStringLiteral("Amostra %1").arg(i, 2, 10, QLatin1Char('0')));
        oil.setType(i % 2 ? QStringLiteral("Derramado") : QStringLiteral("Óleo cru"));
        oil.setStatus(QStringLiteral("Fresco"));
        oil.setCreatedAt(QDateTime::currentDateTime());
        oil.setFidImage(imagem);
        oil.setMsImage(imagem);
        QVERIFY2(repositorio.saveOil(oil), qPrintable(repositorio.lastError()));
    }

    // Sanidade do instrumento: o trace tem que enxergar a consulta do Qt.
    ContadorDeConsultas sonda;
    if (!instalarTrace(&sonda))
        QSKIP("handle sqlite3* indisponivel no driver QSQLITE");
    qDeleteAll(repositorio.getAllOils());
    instalarTrace(nullptr);
    if (sonda.recargasCompletas != 1)
        QSKIP("sqlite3_trace_v2 nao enxerga as consultas do driver (SQLite embutido no Qt?)");
}

void TestSingleCacheReload::cleanup()
{
    instalarTrace(nullptr);
    DatabaseManager::instance().close();
}

void TestSingleCacheReload::editarAmostraRecarregaOCacheUmaVez()
{
    MainWindow janela;
    QCOMPARE(linhas(janela), kAmostras);
    // Biblioteca ordena por nome, igual a getAllOils() - o 1o card e' esta amostra.
    const int oilId = escalar(QStringLiteral("SELECT id FROM oils ORDER BY name LIMIT 1"));

    ContadorDeConsultas contador;
    QVERIFY(instalarTrace(&contador));
    comDialogoRespondido([](QWidget *m) { preencherNomeESalvar(m, QStringLiteral("Amostra editada")); },
        [&] { acionar(janela, oilId, QStringLiteral("Editar")); });
    instalarTrace(nullptr);

    QCOMPARE(contador.recargasCompletas, 1);
    // A edicao chegou ao banco e as abas continuam em dia lendo o cache.
    QCOMPARE(escalar(QStringLiteral("SELECT COUNT(*) FROM oils WHERE name = 'Amostra editada'")), 1);
    QCOMPARE(linhas(janela), kAmostras);
    // E nada de C1 de volta: os cromatogramas sobreviveram a edicao.
    QCOMPARE(escalar(QStringLiteral("SELECT length(fid_image) FROM oils WHERE name = 'Amostra editada'")),
        blobKb() * 1024);
}

void TestSingleCacheReload::cadastrarAmostraRecarregaOCacheUmaVez()
{
    MainWindow janela;
    QPushButton *nova = nullptr;
    for (QPushButton *b : janela.findChild<OilLibraryWidget *>()->findChildren<QPushButton *>()) {
        if (b->text() == QStringLiteral("+ Nova Amostra"))
            nova = b;
    }
    QVERIFY(nova);

    ContadorDeConsultas contador;
    QVERIFY(instalarTrace(&contador));
    comDialogoRespondido([](QWidget *m) { preencherNomeESalvar(m, QStringLiteral("Amostra nova")); },
        [&] { nova->click(); });
    instalarTrace(nullptr);

    QCOMPARE(contador.recargasCompletas, 1);
    QCOMPARE(escalar(QStringLiteral("SELECT COUNT(*) FROM oils")), kAmostras + 1);
    QCOMPARE(linhas(janela), kAmostras + 1);
}

void TestSingleCacheReload::excluirAmostraRecarregaOCacheUmaVez()
{
    MainWindow janela;
    const int oilId = escalar(QStringLiteral("SELECT id FROM oils ORDER BY name LIMIT 1"));

    ContadorDeConsultas contador;
    QVERIFY(instalarTrace(&contador));
    comDialogoRespondido(
        [](QWidget *m) {
            if (auto *box = qobject_cast<QMessageBox *>(m))
                box->button(QMessageBox::Yes)->click();
        },
        [&] { acionar(janela, oilId, QStringLiteral("Excluir")); });
    instalarTrace(nullptr);

    QCOMPARE(contador.recargasCompletas, 1);
    QCOMPARE(escalar(QStringLiteral("SELECT COUNT(*) FROM oils")), kAmostras - 1);
    QCOMPARE(linhas(janela), kAmostras - 1);
}

// DashboardWidget::showEvent() chama refresh(); antes, isso relia o banco
// inteiro a cada troca para a aba.
void TestSingleCacheReload::trocarParaODashboardNaoRecarregaOCache()
{
    MainWindow janela;
    janela.show();
    auto *abas = janela.findChild<QTabWidget *>();
    QVERIFY(abas && qobject_cast<DashboardWidget *>(abas->widget(0)));
    QTest::qWait(20);

    ContadorDeConsultas contador;
    QVERIFY(instalarTrace(&contador));
    abas->setCurrentIndex(1);
    abas->setCurrentIndex(0);
    QTest::qWait(20);
    instalarTrace(nullptr);

    QCOMPARE(contador.recargasCompletas, 0);
}

void TestSingleCacheReload::tempoDeEdicao()
{
    const QString origem = qEnvironmentVariable("BDLGQF_C5_DB");
    if (origem.isEmpty())
        QSKIP("medicao manual: defina BDLGQF_C5_DB=<banco.db>");

    DatabaseManager::instance().close();
    const QString copia = m_dir.filePath(QStringLiteral("medicao.db"));
    QFile::remove(copia);
    QVERIFY(QFile::copy(origem, copia));
    QFile::setPermissions(copia, QFile::ReadOwner | QFile::WriteOwner);
    QVERIFY2(DatabaseManager::instance().initialize(copia), qPrintable(DatabaseManager::instance().lastError()));
    if (qEnvironmentVariableIsSet("BDLGQF_C5_BLOB_KB")) {
        QSqlQuery q(DatabaseManager::instance().getDatabase());
        q.prepare(QStringLiteral("UPDATE oils SET fid_image = :img, ms_image = :img"));
        q.bindValue(QStringLiteral(":img"), QByteArray(blobKb() * 1024, '\x7f'));
        QVERIFY(q.exec());
    }

    MainWindow janela;
    const int amostras = escalar(QStringLiteral("SELECT COUNT(*) FROM oils"));
    const int oilId = escalar(QStringLiteral("SELECT id FROM oils ORDER BY name LIMIT 1"));
    const int repeticoes = 5;

    ContadorDeConsultas contador;
    const bool comTrace = instalarTrace(&contador);
    QElapsedTimer relogio;
    qint64 totalMs = 0;
    for (int r = 0; r < repeticoes; ++r) {
        const QString nome = QStringLiteral("Medicao %1").arg(r);
        relogio.start();
        comDialogoRespondido([&nome](QWidget *m) { preencherNomeESalvar(m, nome); },
            [&] { acionar(janela, oilId, QStringLiteral("Editar")); });
        totalMs += relogio.elapsed();
    }
    instalarTrace(nullptr);

    qInfo().noquote() << QStringLiteral("C5 medicao: %1 amostras, BLOB %2 kB/imagem, %3 edicoes: "
                                        "%4 ms/edicao, %5 recargas completas/edicao")
                             .arg(amostras)
                             .arg(qEnvironmentVariableIsSet("BDLGQF_C5_BLOB_KB") ? blobKb() : 0)
                             .arg(repeticoes)
                             .arg(double(totalMs) / repeticoes, 0, 'f', 1)
                             .arg(comTrace ? QString::number(double(contador.recargasCompletas) / repeticoes)
                                           : QStringLiteral("?"));
}

int main(int argc, char *argv[])
{
    if (qEnvironmentVariableIsEmpty("QT_QPA_PLATFORM"))
        qputenv("QT_QPA_PLATFORM", "offscreen");

    QApplication app(argc, argv);
    TestSingleCacheReload testCase;
    return QTest::qExec(&testCase, argc, argv);
}

#include "tst_SingleCacheReload.moc"
