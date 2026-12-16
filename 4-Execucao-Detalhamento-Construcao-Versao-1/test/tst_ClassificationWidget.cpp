// Aba Classificacao reorganizada (revisao de usabilidade, item 3): dois
// cards - dados da amostra + classificacao atual, e sugestao em destaque +
// decisao. Garante que a reorganizacao nao mudou as regras da aba:
//   - a sugestao pelo grau API aparece, mas NUNCA e' aplicada sozinha no
//     combo de categoria (ClassificationService/convencoes do projeto);
//   - amostra ja classificada vem com categoria e notas pre-carregadas;
//   - salvar grava categoria e notas (agora em varias linhas) e atualiza a
//     "Classificacao atual" com a data.
//
// Precisa de Qt Widgets; offscreen.

#include "ClassificationRepository.h"
#include "ClassificationService.h"
#include "ClassificationWidget.h"
#include "DatabaseManager.h"
#include "Oil.h"
#include "OilRepository.h"
#include "OilService.h"

#include <QApplication>
#include <QComboBox>
#include <QDate>
#include <QDateTime>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <QVariant>
#include <QtTest>

#include <memory>

class TestClassificationWidget : public QObject
{
    Q_OBJECT

private slots:
    void init();
    void cleanup();

    void mostraDadosESugestaoSemAplicarSozinha();
    void amostraSemGrauApiNaoTemSugestao();
    void salvarGravaNotasEmVariasLinhasEAtualizaClassificacaoAtual();
    void amostraJaClassificadaVemPreCarregada();

private:
    int gravar(const QString &nome, std::optional<double> api)
    {
        Oil oil;
        oil.setName(nome);
        oil.setCountry(QStringLiteral("Algeria"));
        oil.setBasin(QStringLiteral("Trias"));
        oil.setType(QStringLiteral("Óleo cru"));
        oil.setStatus(QStringLiteral("Fresco"));
        oil.setApiGravity(api);
        oil.setCreatedAt(QDateTime::currentDateTime());
        return m_oilService->addOil(oil) ? oil.id() : -1;
    }

    void selecionar(ClassificationWidget &aba, int oilId)
    {
        auto *combo = aba.findChildren<QComboBox *>().first(); // 1o combo e' o de amostra
        combo->setCurrentIndex(combo->findData(oilId));
    }

    static QString texto(QWidget &aba, const char *objectName)
    {
        auto *label = aba.findChild<QLabel *>(QString::fromLatin1(objectName));
        return label ? label->text() : QStringLiteral("<sem label %1>").arg(QString::fromLatin1(objectName));
    }

    static QComboBox *comboCategoria(QWidget &aba) { return aba.findChildren<QComboBox *>().at(1); }

    QTemporaryDir m_dir;
    int m_contador = 0;
    std::unique_ptr<OilRepository> m_oilRepo;
    std::unique_ptr<OilService> m_oilService;
    std::unique_ptr<ClassificationRepository> m_classRepo;
    std::unique_ptr<ClassificationService> m_classService;
};

void TestClassificationWidget::init()
{
    QVERIFY(m_dir.isValid());
    QVERIFY2(DatabaseManager::instance().initialize(m_dir.filePath(QStringLiteral("classif_%1.db").arg(++m_contador))),
        qPrintable(DatabaseManager::instance().lastError()));
    m_oilRepo = std::make_unique<OilRepository>();
    m_oilService = std::make_unique<OilService>(m_oilRepo.get());
    m_classRepo = std::make_unique<ClassificationRepository>();
    m_classService = std::make_unique<ClassificationService>(m_classRepo.get());
}

void TestClassificationWidget::cleanup()
{
    m_classService.reset();
    m_classRepo.reset();
    m_oilService.reset();
    m_oilRepo.reset();
    DatabaseManager::instance().close();
}

void TestClassificationWidget::mostraDadosESugestaoSemAplicarSozinha()
{
    gravar(QStringLiteral("A - leve"), 40.2);
    const int id = gravar(QStringLiteral("B - pesado"), 16.0);
    ClassificationWidget aba(m_oilService.get(), m_classService.get());
    selecionar(aba, id);

    QCOMPARE(texto(aba, "countryValue"), QStringLiteral("Algeria"));
    QCOMPARE(texto(aba, "apiValue"), QStringLiteral("16.0°"));
    QCOMPARE(texto(aba, "suggestionCategory"), QStringLiteral("Pesado"));
    QVERIFY(texto(aba, "suggestionBasis").contains(QStringLiteral("16.0")));
    QCOMPARE(texto(aba, "currentClassification"), QStringLiteral("Ainda não classificada."));
    // A regra que nao pode mudar: sugestao so e' exibida.
    QCOMPARE(comboCategoria(aba)->currentIndex(), -1);
}

void TestClassificationWidget::amostraSemGrauApiNaoTemSugestao()
{
    const int id = gravar(QStringLiteral("Tarball sem API"), std::nullopt);
    ClassificationWidget aba(m_oilService.get(), m_classService.get());
    selecionar(aba, id);

    QCOMPARE(texto(aba, "suggestionCategory"), QStringLiteral("—"));
    QVERIFY(texto(aba, "suggestionBasis").contains(QStringLiteral("não informado")));
    QCOMPARE(texto(aba, "apiValue"), QStringLiteral("Não informado"));
}

void TestClassificationWidget::salvarGravaNotasEmVariasLinhasEAtualizaClassificacaoAtual()
{
    const int id = gravar(QStringLiteral("B - pesado"), 16.0);
    ClassificationWidget aba(m_oilService.get(), m_classService.get());
    selecionar(aba, id);

    comboCategoria(aba)->setCurrentText(QStringLiteral("Médio"));
    const QString notas = QStringLiteral("Revisado com o GC-MS.\nDivergente da sugestão por mistura.");
    aba.findChild<QPlainTextEdit *>()->setPlainText(notas);
    for (QPushButton *b : aba.findChildren<QPushButton *>())
        if (b->text() == QStringLiteral("Salvar Classificação"))
            b->click();

    QSqlQuery query(DatabaseManager::instance().getDatabase());
    QVERIFY(query.exec(QStringLiteral("SELECT category, notes FROM oil_classifications WHERE oil_id = %1").arg(id))
        && query.next());
    QCOMPARE(query.value(0).toString(), QStringLiteral("Médio"));
    QCOMPARE(query.value(1).toString(), notas);

    const QString atual = texto(aba, "currentClassification");
    QVERIFY2(atual.startsWith(QStringLiteral("Médio, em ")), qPrintable(atual));
    QVERIFY2(atual.contains(QDate::currentDate().toString(QStringLiteral("dd/MM/yyyy"))), qPrintable(atual));
}

void TestClassificationWidget::amostraJaClassificadaVemPreCarregada()
{
    const int outra = gravar(QStringLiteral("A - leve"), 40.2);
    const int id = gravar(QStringLiteral("B - pesado"), 16.0);
    QVERIFY(m_classService->classifyOil(id, QStringLiteral("Extra-Pesado"), QStringLiteral("linha 1\nlinha 2")));

    ClassificationWidget aba(m_oilService.get(), m_classService.get());
    selecionar(aba, outra);
    selecionar(aba, id);

    QCOMPARE(comboCategoria(aba)->currentText(), QStringLiteral("Extra-Pesado"));
    QCOMPARE(aba.findChild<QPlainTextEdit *>()->toPlainText(), QStringLiteral("linha 1\nlinha 2"));
    QVERIFY(texto(aba, "currentClassification").startsWith(QStringLiteral("Extra-Pesado, em ")));
}

int main(int argc, char *argv[])
{
    if (qEnvironmentVariableIsEmpty("QT_QPA_PLATFORM"))
        qputenv("QT_QPA_PLATFORM", "offscreen");
    QApplication app(argc, argv);
    TestClassificationWidget testCase;
    return QTest::qExec(&testCase, argc, argv);
}

#include "tst_ClassificationWidget.moc"
