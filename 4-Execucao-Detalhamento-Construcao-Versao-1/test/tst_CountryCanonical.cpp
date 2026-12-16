// "Brasil" x "Brazil" (revisao de usabilidade, item 1): as Estatisticas
// mostravam o mesmo pais em duas categorias - 31 amostras do TCC gravadas
// como "Brasil" e 3 de Peters et al. 2005 como "Brazil". Grafia canonica do
// projeto: ingles, igual aos demais 12 paises do banco.
//
// OilService::canonicalCountry() normaliza caixa, acento e espacos, mapeia o
// sinonimo conhecido e reaproveita a grafia ja gravada; addOil()/updateOil()
// aplicam antes de gravar. O AddOilDialog autocompleta com os paises
// existentes.
//
// Precisa de Qt Widgets (autocompletar do dialogo); offscreen.

#include "AddOilDialog.h"
#include "DatabaseManager.h"
#include "Oil.h"
#include "OilRepository.h"
#include "OilService.h"

#include <QAbstractItemModel>
#include <QApplication>
#include <QCompleter>
#include <QDateTime>
#include <QLineEdit>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <QVariant>
#include <QtTest>

#include <memory>

class TestCountryCanonical : public QObject
{
    Q_OBJECT

private slots:
    void init();
    void cleanup();

    void cadastroNormalizaPais_data();
    void cadastroNormalizaPais();
    void edicaoTambemNormaliza();
    void estatisticaDePaisFicaNumaCategoria();
    void dialogoAutocompletaComPaisesExistentes();

private:
    int gravar(const QString &nome, const QString &pais)
    {
        Oil oil;
        oil.setName(nome);
        oil.setCountry(pais);
        oil.setType(QStringLiteral("Óleo cru"));
        oil.setStatus(QStringLiteral("Fresco"));
        oil.setCreatedAt(QDateTime::currentDateTime());
        return m_servico->addOil(oil) ? oil.id() : -1;
    }

    static QString paisNoBanco(int oilId)
    {
        QSqlQuery query(DatabaseManager::instance().getDatabase());
        query.prepare(QStringLiteral("SELECT country FROM oils WHERE id = :id"));
        query.bindValue(QStringLiteral(":id"), oilId);
        return query.exec() && query.next() ? query.value(0).toString() : QStringLiteral("<ausente>");
    }

    QTemporaryDir m_dir;
    int m_contador = 0;
    std::unique_ptr<OilRepository> m_repositorio;
    std::unique_ptr<OilService> m_servico;
};

void TestCountryCanonical::init()
{
    QVERIFY(m_dir.isValid());
    QVERIFY2(DatabaseManager::instance().initialize(m_dir.filePath(QStringLiteral("pais_%1.db").arg(++m_contador))),
        qPrintable(DatabaseManager::instance().lastError()));
    m_repositorio = std::make_unique<OilRepository>();
    m_servico = std::make_unique<OilService>(m_repositorio.get());

    // Base parecida com o banco real: paises em ingles, um com acento.
    QVERIFY(gravar(QStringLiteral("Peters - Campos"), QStringLiteral("Brazil")) > 0);
    QVERIFY(gravar(QStringLiteral("Peters - Zakum"), QStringLiteral("United Arab Emirates")) > 0);
    QVERIFY(gravar(QStringLiteral("Lab - Magdalena"), QStringLiteral("Colômbia")) > 0);
}

void TestCountryCanonical::cleanup()
{
    m_servico.reset();
    m_repositorio.reset();
    DatabaseManager::instance().close();
}

void TestCountryCanonical::cadastroNormalizaPais_data()
{
    QTest::addColumn<QString>("digitado");
    QTest::addColumn<QString>("gravado");
    QTest::newRow("sinonimo em portugues") << QStringLiteral("Brasil") << QStringLiteral("Brazil");
    QTest::newRow("sinonimo em maiusculas") << QStringLiteral("BRASIL") << QStringLiteral("Brazil");
    QTest::newRow("sinonimo com acento") << QStringLiteral("Brasíl") << QStringLiteral("Brazil");
    QTest::newRow("canonico com caixa e espacos") << QStringLiteral("  brazil ") << QStringLiteral("Brazil");
    QTest::newRow("existente em minusculas") << QStringLiteral("united  arab emirates") << QStringLiteral("United Arab Emirates");
    QTest::newRow("existente sem o acento") << QStringLiteral("colombia") << QStringLiteral("Colômbia");
    QTest::newRow("pais novo fica como digitado") << QStringLiteral(" Argentina ") << QStringLiteral("Argentina");
    QTest::newRow("vazio continua vazio") << QString() << QString();
}

void TestCountryCanonical::cadastroNormalizaPais()
{
    QFETCH(QString, digitado);
    QFETCH(QString, gravado);
    const int id = gravar(QStringLiteral("Nova"), digitado);
    QVERIFY2(id > 0, qPrintable(m_servico->lastError()));
    QCOMPARE(paisNoBanco(id), gravado);
    QCOMPARE(m_servico->getOilById(id)->country(), gravado);
}

void TestCountryCanonical::edicaoTambemNormaliza()
{
    const int id = gravar(QStringLiteral("Tarball TCC"), QStringLiteral("Argentina"));
    Oil editado = *m_servico->getOilById(id);
    editado.setCountry(QStringLiteral("brasil"));
    QVERIFY2(m_servico->updateOil(editado), qPrintable(m_servico->lastError()));
    QCOMPARE(paisNoBanco(id), QStringLiteral("Brazil"));
    QCOMPARE(m_servico->getOilById(id)->country(), QStringLiteral("Brazil"));
}

// O sintoma original: o mesmo pais em duas categorias.
void TestCountryCanonical::estatisticaDePaisFicaNumaCategoria()
{
    gravar(QStringLiteral("TCC 1"), QStringLiteral("Brasil"));
    gravar(QStringLiteral("TCC 2"), QStringLiteral("Brasil"));
    const QVector<QString> paises = m_servico->getAvailableCountries();
    QCOMPARE(paises.count(QStringLiteral("Brazil")), 1);
    QVERIFY(!paises.contains(QStringLiteral("Brasil")));

    QSqlQuery query(DatabaseManager::instance().getDatabase());
    QVERIFY(query.exec(QStringLiteral("SELECT COUNT(*) FROM oils WHERE country = 'Brazil'")) && query.next());
    QCOMPARE(query.value(0).toInt(), 3);
}

void TestCountryCanonical::dialogoAutocompletaComPaisesExistentes()
{
    AddOilDialog dialogo(m_servico.get());
    const QList<QLineEdit *> campos = dialogo.findChildren<QLineEdit *>();
    QVERIFY(campos.size() >= 2);
    QCompleter *completer = campos.at(1)->completer(); // Nome, Pais, Bacia, Formacao
    QVERIFY2(completer, "campo Pais sem autocompletar");
    QCOMPARE(completer->caseSensitivity(), Qt::CaseInsensitive);

    QStringList sugeridos;
    for (int i = 0; i < completer->model()->rowCount(); ++i)
        sugeridos << completer->model()->index(i, 0).data().toString();
    QCOMPARE(sugeridos, (QStringList{QStringLiteral("Brazil"), QStringLiteral("Colômbia"),
                            QStringLiteral("United Arab Emirates")}));
}

int main(int argc, char *argv[])
{
    if (qEnvironmentVariableIsEmpty("QT_QPA_PLATFORM"))
        qputenv("QT_QPA_PLATFORM", "offscreen");
    QApplication app(argc, argv);
    TestCountryCanonical testCase;
    return QTest::qExec(&testCase, argc, argv);
}

#include "tst_CountryCanonical.moc"
