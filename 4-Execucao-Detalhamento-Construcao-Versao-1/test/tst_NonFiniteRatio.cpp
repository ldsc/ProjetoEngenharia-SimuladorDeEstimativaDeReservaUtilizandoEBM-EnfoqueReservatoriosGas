// Regressao do achado C4 da auditoria: razao manual NaN/infinito chegava ao
// dendrograma, a busca do par mais proximo nunca atribuia bestA/bestB (toda
// comparacao com NaN e' falsa) e o passo seguinte lia clusterId[-1].
//
// Uma camada por teste, de fora pra dentro:
//   1. GeochemistryService::registerManualRatio() recusa NaN/+inf/-inf antes
//      do repositorio;
//   2. MultivariateMatrixBuilder::buildStandardizedMatrix() recusa coluna
//      com desvio padrao nao finito (a guarda antiga era so == 0.0), sem
//      mudar a padronizacao N-1;
//   3. HierarchicalClusterService::findClosestPair() devolve false com
//      matriz sintetica sem distancia finita, em vez de deixar -1.
// Mais um caso de ponta a ponta: infinito gravado direto no repositorio
// (pulando a camada 1) faz computeClusters() devolver erro, sem travar.
//
// Sem interface e sem Qt Widgets.

#include "DatabaseManager.h"
#include "GeochemistryRepository.h"
#include "GeochemistryService.h"
#include "HierarchicalClusterService.h"
#include "MultivariateMatrixBuilder.h"
#include "Oil.h"
#include "OilRatio.h"
#include "OilRepository.h"
#include "OilService.h"

#include <Eigen/Dense>

#include <QDateTime>
#include <QSqlQuery>
#include <QString>
#include <QTemporaryDir>
#include <QVariant>
#include <QtTest>

#include <cmath>
#include <limits>

namespace {
const double kNaN = std::numeric_limits<double>::quiet_NaN();
const double kInf = std::numeric_limits<double>::infinity();

// Uma amostra por valor, todas com a mesma unica formula - entrada no
// formato de MultivariateMatrixBuilder::loadRatiosPerOil().
QVector<QMap<QString, double>> coluna(const QString &formula, const QVector<double> &valores)
{
    QVector<QMap<QString, double>> porAmostra;
    for (double v : valores)
        porAmostra.append({{formula, v}});
    return porAmostra;
}
}

class TestNonFiniteRatio : public QObject
{
    Q_OBJECT

private slots:
    void init();
    void cleanup();

    void camada1RazaoManualNaoFinitaNaoChegaAoBanco_data();
    void camada1RazaoManualNaoFinitaNaoChegaAoBanco();
    void camada2PadronizacaoRecusaDesvioNaoFinito_data();
    void camada2PadronizacaoRecusaDesvioNaoFinito();
    void camada2DesvioSubnormalNaoEAlcancavel();
    void camada2PadronizacaoFinitaContinuaNMenos1();
    void camada3BuscaSemDistanciaFinitaDevolveFalse();
    void pontaAPontaInfinitoNoBancoViraErroNoDendrograma();

private:
    static int criarAmostra(OilRepository &repositorio, const QString &nome)
    {
        Oil oil;
        oil.setName(nome);
        oil.setType(QStringLiteral("Óleo cru"));
        oil.setStatus(QStringLiteral("Fresco"));
        oil.setCreatedAt(QDateTime::currentDateTime());
        return repositorio.saveOil(oil) ? oil.id() : -1;
    }

    static int razoesNoBanco(int oilId)
    {
        QSqlQuery query(DatabaseManager::instance().getDatabase());
        query.prepare(QStringLiteral("SELECT COUNT(*) FROM oil_ratios WHERE oil_id = :id"));
        query.bindValue(QStringLiteral(":id"), oilId);
        if (!query.exec() || !query.next())
            return -1;
        return query.value(0).toInt();
    }

    QTemporaryDir m_dir;
    int m_contador = 0;
};

void TestNonFiniteRatio::init()
{
    QVERIFY2(m_dir.isValid(), "nao foi possivel criar o diretorio temporario");
    const QString caminho = m_dir.filePath(QStringLiteral("bdlgqf_c4_%1.db").arg(++m_contador));
    QVERIFY2(DatabaseManager::instance().initialize(caminho),
        qPrintable(DatabaseManager::instance().lastError()));
}

void TestNonFiniteRatio::cleanup()
{
    DatabaseManager::instance().close();
}

void TestNonFiniteRatio::camada1RazaoManualNaoFinitaNaoChegaAoBanco_data()
{
    QTest::addColumn<double>("valor");
    QTest::newRow("NaN") << kNaN;
    QTest::newRow("+infinito") << kInf;
    QTest::newRow("-infinito") << -kInf;
}

void TestNonFiniteRatio::camada1RazaoManualNaoFinitaNaoChegaAoBanco()
{
    QFETCH(double, valor);

    OilRepository oilRepo;
    GeochemistryRepository geoRepo;
    OilService oilService(&oilRepo);
    GeochemistryService servico(&geoRepo, &oilRepo, &oilService);
    const int oilId = criarAmostra(oilRepo, QStringLiteral("Amostra C4"));
    QVERIFY(oilId > 0);

    QVERIFY2(!servico.registerManualRatio(oilId, QStringLiteral("Pr/Ph"), QStringLiteral("Pr/Ph"), valor),
        "valor nao finito foi aceito");
    // A mensagem e' a da guarda, nao um erro de SQL: NaN sem a guarda
    // tambem falharia (SQLite grava NaN como NULL, e value e' NOT NULL), mas
    // no banco - infinito, por outro lado, era gravado.
    QVERIFY2(servico.lastError().contains(QStringLiteral("finito")), qPrintable(servico.lastError()));
    QCOMPARE(razoesNoBanco(oilId), 0);

    // Controle: valor finito na mesma amostra continua passando.
    QVERIFY2(servico.registerManualRatio(oilId, QStringLiteral("Pr/Ph"), QStringLiteral("Pr/Ph"), 1.42),
        qPrintable(servico.lastError()));
    QCOMPARE(razoesNoBanco(oilId), 1);
}

void TestNonFiniteRatio::camada2PadronizacaoRecusaDesvioNaoFinito_data()
{
    QTest::addColumn<QVector<double>>("valores");
    // NaN na coluna: media e desvio viram NaN - a guarda antiga (== 0.0) deixava passar.
    QTest::newRow("NaN na coluna") << QVector<double>{1.0, kNaN, 2.0, 3.0};
    // +inf na coluna: inf - inf na centralizacao = NaN.
    QTest::newRow("+infinito na coluna") << QVector<double>{1.0, kInf, 2.0, 3.0};
    QTest::newRow("-infinito na coluna") << QVector<double>{1.0, -kInf, 2.0, 3.0};
    // Todos finitos, mas o quadrado do desvio estoura: variancia e desvio infinitos.
    QTest::newRow("quadrado que estoura") << QVector<double>{1e200, -1e200, 3e200, -3e200};
}

void TestNonFiniteRatio::camada2PadronizacaoRecusaDesvioNaoFinito()
{
    QFETCH(QVector<double>, valores);
    const QString formula = QStringLiteral("Ts/(Ts + Tm)");

    QString erro;
    const auto matriz = MultivariateMatrixBuilder::buildStandardizedMatrix(
        coluna(formula, valores), {formula}, &erro);
    QVERIFY2(!matriz.has_value(), "coluna com desvio nao finito foi padronizada");
    QVERIFY2(erro.contains(QStringLiteral("não finito")) && erro.contains(formula), qPrintable(erro));
}

// O desvio e' sqrt(variancia): o menor double positivo (denorm_min, ~4.9e-324)
// tem raiz ~2.2e-162, normal - entao stdDev nunca e' subnormal. Desvios
// minusculos ou viram variancia 0 (guarda de zero) ou dao desvio normal, e
// a divisao fica limitada por sqrt(N-1). Fixa isso aqui, pra que a ausencia
// de uma checagem de subnormal na guarda seja uma decisao verificada.
void TestNonFiniteRatio::camada2DesvioSubnormalNaoEAlcancavel()
{
    QCOMPARE(std::fpclassify(std::sqrt(std::numeric_limits<double>::denorm_min())), FP_NORMAL);

    const QString formula = QStringLiteral("C27/C29");
    QString erro;

    // Desvios subnormais: quadrados arredondam pra 0 -> variancia zero.
    const auto zero = MultivariateMatrixBuilder::buildStandardizedMatrix(
        coluna(formula, {0.0, std::numeric_limits<double>::denorm_min(), 0.0,
                            std::numeric_limits<double>::denorm_min()}),
        {formula}, &erro);
    QVERIFY(!zero.has_value());
    QVERIFY2(erro.contains(QStringLiteral("variância zero")), qPrintable(erro));

    // Desvios no limite do underflow do quadrado: se padronizar, sai finito.
    erro.clear();
    const auto limite = MultivariateMatrixBuilder::buildStandardizedMatrix(
        coluna(formula, {0.0, 1e-160, 2e-160, 3e-160}), {formula}, &erro);
    if (limite.has_value())
        QVERIFY2(limite->allFinite(), "padronizacao devolveu matriz com valor nao finito");
}

// Guarda nova nao muda o divisor: {1, 2, 3} -> media 2, desvio amostral 1.
void TestNonFiniteRatio::camada2PadronizacaoFinitaContinuaNMenos1()
{
    const QString formula = QStringLiteral("Pr/Ph");
    QString erro;
    const auto matriz = MultivariateMatrixBuilder::buildStandardizedMatrix(
        coluna(formula, {1.0, 2.0, 3.0}), {formula}, &erro);
    QVERIFY2(matriz.has_value(), qPrintable(erro));
    QCOMPARE((*matriz)(0, 0), -1.0);
    QCOMPARE((*matriz)(1, 0), 0.0);
    QCOMPARE((*matriz)(2, 0), 1.0);
}

void TestNonFiniteRatio::camada3BuscaSemDistanciaFinitaDevolveFalse()
{
    int a = 99;
    int b = 99;
    double d = 0.0;

    // So NaN: nenhuma comparacao passa - antes o laco terminava com -1.
    Eigen::MatrixXd soNaN = Eigen::MatrixXd::Constant(3, 3, kNaN);
    QVERIFY(!HierarchicalClusterService::findClosestPair(soNaN, {true, true, true}, &a, &b, &d));
    QCOMPARE(a, -1);
    QCOMPARE(b, -1);

    // So infinito: inf < max tambem e' falso.
    Eigen::MatrixXd soInf = Eigen::MatrixXd::Constant(3, 3, kInf);
    QVERIFY(!HierarchicalClusterService::findClosestPair(soInf, {true, true, true}, &a, &b, &d));
    QCOMPARE(a, -1);

    // Menos de 2 ativos: nada a comparar.
    Eigen::MatrixXd finita = Eigen::MatrixXd::Constant(3, 3, 1.0);
    QVERIFY(!HierarchicalClusterService::findClosestPair(finita, {false, true, false}, &a, &b, &d));

    // Controle: com uma distancia finita, ela e' a escolhida.
    Eigen::MatrixXd mista = Eigen::MatrixXd::Constant(3, 3, kNaN);
    mista(1, 2) = mista(2, 1) = 0.5;
    QVERIFY(HierarchicalClusterService::findClosestPair(mista, {true, true, true}, &a, &b, &d));
    QCOMPARE(a, 1);
    QCOMPARE(b, 2);
    QCOMPARE(d, 0.5);
}

void TestNonFiniteRatio::pontaAPontaInfinitoNoBancoViraErroNoDendrograma()
{
    OilRepository oilRepo;
    GeochemistryRepository geoRepo;
    OilService oilService(&oilRepo);
    GeochemistryService servico(&geoRepo, &oilRepo, &oilService);

    // Grava direto pelo repositorio - o caminho que a camada 1 nao cobre
    // (ex.: banco antigo, ou mesclado de outro laboratorio).
    QVector<int> ids;
    for (int i = 0; i < 4; ++i) {
        const int oilId = criarAmostra(oilRepo, QStringLiteral("Amostra %1").arg(i));
        QVERIFY(oilId > 0);
        ids.append(oilId);
        for (const QString &formula : {QStringLiteral("Pr/Ph"), QStringLiteral("C27/C29")}) {
            OilRatio ratio;
            ratio.oilId = oilId;
            ratio.name = formula;
            ratio.formula = formula;
            ratio.value = (i == 2 && formula == QStringLiteral("Pr/Ph")) ? kInf : 1.0 + i * 0.3;
            QVERIFY2(geoRepo.saveRatio(ratio), qPrintable(geoRepo.lastError()));
        }
    }

    HierarchicalClusterService hca(&servico);
    for (auto metodo : {HierarchicalClusterService::LinkageMethod::WardD2,
             HierarchicalClusterService::LinkageMethod::Single}) {
        const auto resultado = hca.computeClusters(ids, {}, metodo);
        QVERIFY2(!resultado.has_value(), "dendrograma calculado com razao infinita");
        QVERIFY2(hca.lastError().contains(QStringLiteral("não finito")), qPrintable(hca.lastError()));
    }
}

QTEST_GUILESS_MAIN(TestNonFiniteRatio)

#include "tst_NonFiniteRatio.moc"
