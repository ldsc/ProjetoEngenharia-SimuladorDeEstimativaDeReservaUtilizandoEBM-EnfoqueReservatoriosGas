// Ano de descoberta ausente no AddOilDialog.
//
// Convencao do projeto: discovery_year = 0 e' "nao informado" (Biblioteca,
// Exportacao e Comparar ja mostram "N/D"/"-" para <= 0; as 51 amostras do
// banco real tem 0). O QSpinBox do dialogo tinha minimo 1900: ao editar, o 0
// virava 1900 na tela e buildOilFromForm() gravava 1900 - abrir qualquer
// amostra e salvar sem mexer no campo inventava um ano. No cadastro, o
// padrao era o ano corrente, mesmo problema.
//
// Precisa de Qt Widgets; main() forca a plataforma offscreen.

#include "AddOilDialog.h"
#include "DatabaseManager.h"
#include "Oil.h"
#include "OilRepository.h"
#include "OilService.h"

#include <QApplication>
#include <QDateTime>
#include <QDialogButtonBox>
#include <QLineEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <QTimer>
#include <QVariant>
#include <QtTest>

#include <memory>

class TestAddOilDialogDiscoveryYear : public QObject
{
    Q_OBJECT

private slots:
    void init();
    void cleanup();

    void edicaoDeAmostraSemAnoMostraNaoInformadoENaoInventaAno();
    void edicaoDeAmostraComAnoPreservaOAno();
    void cadastroComecaSemAnoEGravaZero();
    void anoEscolhidoPeloUsuarioEGravado();

private:
    static int anoNoBanco(int oilId)
    {
        QSqlQuery query(DatabaseManager::instance().getDatabase());
        query.prepare(QStringLiteral("SELECT discovery_year FROM oils WHERE id = :id"));
        query.bindValue(QStringLiteral(":id"), oilId);
        return query.exec() && query.next() ? query.value(0).toInt() : -1;
    }

    // O unico QSpinBox do formulario e' o ano (profundidade/grau API/lat/long
    // sao QDoubleSpinBox, que nao herda de QSpinBox).
    static QSpinBox *campoAno(QWidget *dialogo) { return dialogo->findChild<QSpinBox *>(); }

    static void salvar(AddOilDialog &dialogo)
    {
        QTimer watchdog;
        watchdog.setSingleShot(true);
        QObject::connect(&watchdog, &QTimer::timeout, [] {
            if (QWidget *modal = QApplication::activeModalWidget())
                modal->close();
        });
        watchdog.start(3000);
        dialogo.findChild<QDialogButtonBox *>()->button(QDialogButtonBox::Save)->click();
        watchdog.stop();
    }

    int gravar(int ano)
    {
        Oil oil;
        oil.setName(QStringLiteral("Amostra %1").arg(++m_nomes));
        oil.setType(QStringLiteral("Derramado"));
        oil.setStatus(QStringLiteral("Pendente"));
        oil.setDiscoveryYear(ano);
        oil.setCreatedAt(QDateTime::currentDateTime());
        return m_servico->addOil(oil) ? oil.id() : -1;
    }

    QTemporaryDir m_dir;
    int m_contador = 0;
    int m_nomes = 0;
    std::unique_ptr<OilRepository> m_repositorio;
    std::unique_ptr<OilService> m_servico;
};

void TestAddOilDialogDiscoveryYear::init()
{
    QVERIFY2(m_dir.isValid(), "nao foi possivel criar o diretorio temporario");
    const QString caminho = m_dir.filePath(QStringLiteral("ano_%1.db").arg(++m_contador));
    QVERIFY2(DatabaseManager::instance().initialize(caminho), qPrintable(DatabaseManager::instance().lastError()));
    m_repositorio = std::make_unique<OilRepository>();
    m_servico = std::make_unique<OilService>(m_repositorio.get());
}

void TestAddOilDialogDiscoveryYear::cleanup()
{
    m_servico.reset();
    m_repositorio.reset();
    DatabaseManager::instance().close();
}

void TestAddOilDialogDiscoveryYear::edicaoDeAmostraSemAnoMostraNaoInformadoENaoInventaAno()
{
    const int id = gravar(0);
    QVERIFY(id > 0);

    AddOilDialog dialogo(m_servico.get(), m_servico->getOilById(id));
    QSpinBox *ano = campoAno(&dialogo);
    QVERIFY(ano);
    // Estado explicito, igual Profundidade/Grau API.
    QCOMPARE(ano->text(), QStringLiteral("Não informado"));

    salvar(dialogo);
    QCOMPARE(dialogo.result(), static_cast<int>(QDialog::Accepted));
    QCOMPARE(anoNoBanco(id), 0); // antes do fix: 1900
}

void TestAddOilDialogDiscoveryYear::edicaoDeAmostraComAnoPreservaOAno()
{
    const int id = gravar(1974);
    AddOilDialog dialogo(m_servico.get(), m_servico->getOilById(id));
    QCOMPARE(campoAno(&dialogo)->value(), 1974);
    salvar(dialogo);
    QCOMPARE(anoNoBanco(id), 1974);
}

void TestAddOilDialogDiscoveryYear::cadastroComecaSemAnoEGravaZero()
{
    AddOilDialog dialogo(m_servico.get());
    QCOMPARE(campoAno(&dialogo)->text(), QStringLiteral("Não informado"));
    dialogo.findChild<QLineEdit *>()->setText(QStringLiteral("Tarball nova"));
    salvar(dialogo);
    QCOMPARE(dialogo.result(), static_cast<int>(QDialog::Accepted));

    QSqlQuery query(DatabaseManager::instance().getDatabase());
    QVERIFY(query.exec(QStringLiteral("SELECT discovery_year FROM oils WHERE name = 'Tarball nova'")) && query.next());
    QCOMPARE(query.value(0).toInt(), 0); // antes do fix: ano corrente
}

void TestAddOilDialogDiscoveryYear::anoEscolhidoPeloUsuarioEGravado()
{
    const int id = gravar(0);
    AddOilDialog dialogo(m_servico.get(), m_servico->getOilById(id));
    campoAno(&dialogo)->setValue(1998);
    salvar(dialogo);
    QCOMPARE(anoNoBanco(id), 1998);
}

int main(int argc, char *argv[])
{
    if (qEnvironmentVariableIsEmpty("QT_QPA_PLATFORM"))
        qputenv("QT_QPA_PLATFORM", "offscreen");
    QApplication app(argc, argv);
    TestAddOilDialogDiscoveryYear testCase;
    return QTest::qExec(&testCase, argc, argv);
}

#include "tst_AddOilDialogDiscoveryYear.moc"
