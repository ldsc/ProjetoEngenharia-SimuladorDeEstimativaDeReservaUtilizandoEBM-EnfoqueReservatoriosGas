// Fluxos completos do usuario, pela camada de servico (a mesma que as
// telas usam): cadastrar/editar/buscar/excluir com cascata, importar
// compostos com virgula decimal e calcular razao, comparar, estatistica,
// classificar, exportar (CSV/JSON/PDF), PCA/HCA, correlacao por
// biomarcador, mesclar banco externo, grupos e fotos, e exportar figura
// do artigo em PNG/SVG/PDF. A varredura de cliques da interface
// (todas as abas, botoes e menus) fica fora daqui - ver o registro da
// auditoria de 03/10/2026 no Planejamento.
#include "ChartTemplates.h"
#include "DatabaseBackup.h"
#include <QDir>
#include <QSqlDatabase>
#include "ClassificationRepository.h"
#include "ClassificationService.h"
#include "ComparisonService.h"
#include "CorrelationService.h"
#include "DatabaseManager.h"
#include "ExportService.h"
#include "FigureExporter.h"
#include "FigureRenderer.h"
#include "GeochemistryRepository.h"
#include "GeochemistryService.h"
#include "HierarchicalClusterService.h"
#include "MergeService.h"
#include "Oil.h"
#include "OilRepository.h"
#include "OilService.h"
#include "PcaService.h"
#include "SampleGroupRepository.h"
#include "SampleGroupService.h"
#include "StatisticsService.h"

#include <QFile>
#include <QImage>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <QtTest>

#include <cmath>

class TestUserWorkflows : public QObject
{
    Q_OBJECT

private slots:
    void init();
    void cleanup();
    void cadastrarEditarBuscarExcluirEmCascata();
    void importarCompostosComVirgulaECalcularRazao();
    void compararEstatisticaEClassificar();
    void exportarCsvJsonPdf();
    void pcaEDendrogramaComRazoes();
    void correlacaoPorBiomarcador();
    void mesclarBancoExterno();
    void gruposEFotos();
    void exportarFiguraDoArtigo();

private:
    int addOil(const QString &name, double api, const QString &country = QStringLiteral("Brasil"));
    void addRatios(int oilId, const QList<double> &values);
    int count(const QString &sql);

    QTemporaryDir m_dir;
    std::unique_ptr<OilRepository> m_repo;
    std::unique_ptr<OilService> m_oils;
    std::unique_ptr<GeochemistryRepository> m_geoRepo;
    std::unique_ptr<GeochemistryService> m_geo;
};

void TestUserWorkflows::init()
{
    static int n = 0;
    QVERIFY(DatabaseManager::instance().initialize(m_dir.filePath(QStringLiteral("w%1.db").arg(++n))));
    m_repo = std::make_unique<OilRepository>();
    m_oils = std::make_unique<OilService>(m_repo.get());
    m_geoRepo = std::make_unique<GeochemistryRepository>();
    m_geo = std::make_unique<GeochemistryService>(m_geoRepo.get(), m_repo.get(), m_oils.get());
}

void TestUserWorkflows::cleanup()
{
    m_geo.reset();
    m_geoRepo.reset();
    m_oils.reset();
    m_repo.reset();
    DatabaseManager::instance().close();
}

int TestUserWorkflows::addOil(const QString &name, double api, const QString &country)
{
    Oil oil;
    oil.setName(name);
    oil.setCountry(country);
    oil.setBasin(QStringLiteral("Campos"));
    oil.setType(QStringLiteral("Óleo cru"));
    oil.setStatus(QStringLiteral("Fresco"));
    oil.setApiGravity(api);
    oil.setDepth(1000 + api * 10);
    return m_oils->addOil(oil) ? oil.id() : -1;
}

void TestUserWorkflows::addRatios(int oilId, const QList<double> &values)
{
    const QStringList names = {QStringLiteral("Ts/(Ts+Tm)"), QStringLiteral("H29/H30"), QStringLiteral("Gam/H30"),
        QStringLiteral("%C27"), QStringLiteral("Tr24/Tr23")};
    for (int i = 0; i < values.size(); ++i)
        QVERIFY(m_geo->registerManualRatio(oilId, QStringLiteral("teste"), names.at(i), values.at(i)));
}

int TestUserWorkflows::count(const QString &sql)
{
    QSqlQuery q(DatabaseManager::instance().getDatabase());
    return q.exec(sql) && q.next() ? q.value(0).toInt() : -1;
}

void TestUserWorkflows::cadastrarEditarBuscarExcluirEmCascata()
{
    Oil invalid;
    QVERIFY(!m_oils->addOil(invalid));
    QVERIFY(!m_oils->lastError().isEmpty());

    const int id = addOil(QStringLiteral("B01PIAC0623"), 22.5);
    QVERIFY(id > 0);
    Oil edited = *m_oils->getOilById(id);
    edited.setFormation(QStringLiteral("Macaé"));
    QVERIFY(m_oils->updateOil(edited));
    QCOMPARE(m_oils->getOilById(id)->formation(), QStringLiteral("Macaé"));
    QCOMPARE(m_oils->searchOils(QStringLiteral("PIAC")).size(), 1);

    QVERIFY(m_geo->addCompound(id, QStringLiteral("Pristano"), QStringLiteral("Isoprenoides"), QStringLiteral("FID"), 10.0));
    addRatios(id, {0.5, 0.6});
    SampleGroupRepository groupRepo;
    SampleGroupService groups(&groupRepo);
    SampleGroup g;
    g.name = QStringLiteral("Grupo A");
    g.oilIds = {id};
    QVERIFY(groups.saveGroup(g));

    QVERIFY(m_oils->deleteOil(id));
    QCOMPARE(m_oils->getAllOils().size(), 0);
    QCOMPARE(count(QStringLiteral("SELECT COUNT(*) FROM compound_measurements")), 0);
    QCOMPARE(count(QStringLiteral("SELECT COUNT(*) FROM oil_ratios")), 0);
    QCOMPARE(count(QStringLiteral("SELECT COUNT(*) FROM sample_group_members")), 0);
}

void TestUserWorkflows::importarCompostosComVirgulaECalcularRazao()
{
    const int id = addOil(QStringLiteral("Amostra"), 30);
    const int imported = m_geo->importCompounds(id, QStringLiteral("FID"),
        QStringLiteral("Pristano\t12450,5\t10,1\nFitano\t6225,25\nlinha ruim\tabc\n"));
    QCOMPARE(imported, 2);
    const double ratio = m_geo->calculateRatio(id, QStringLiteral("Pristano/Fitano"));
    QVERIFY2(m_geo->lastError().isEmpty(), qPrintable(m_geo->lastError()));
    QCOMPARE(ratio, 2.0);
    QVERIFY(m_geo->registerRatio(id, QStringLiteral("Pr/Ph"), QStringLiteral("Pristano/Fitano"), false));
    QCOMPARE(m_geo->getRatios(id).first().value, 2.0);
    // razao manual com NaN e' recusada
    QVERIFY(!m_geo->registerManualRatio(id, QStringLiteral("x"), QStringLiteral("x"), std::nan("")));
}

void TestUserWorkflows::compararEstatisticaEClassificar()
{
    // backup: copia legivel e no maximo kBackupsKept arquivos
    QTemporaryDir folder;
    {
        QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), QStringLiteral("bk"));
        db.setDatabaseName(folder.filePath(QStringLiteral("a.db")));
        QVERIFY(db.open());
        QVERIFY(QSqlQuery(db).exec(QStringLiteral("CREATE TABLE t (x)")));
        for (int i = 0; i < kBackupsKept + 2; ++i) {
            QVERIFY(backupDatabase(db, QStringLiteral("teste")));
            QTest::qWait(5);
        }
        QCOMPARE(QDir(folder.filePath(QStringLiteral("backups"))).entryList(QDir::Files).size(), kBackupsKept);
    }
    QSqlDatabase::removeDatabase(QStringLiteral("bk"));

    const int a = addOil(QStringLiteral("A"), 20), b = addOil(QStringLiteral("B"), 21);
    addOil(QStringLiteral("C"), 40, QStringLiteral("Angola"));
    ComparisonService comparison(m_oils.get());
    const ComparisonResult r = comparison.compareOils(*m_oils->getOilById(a), *m_oils->getOilById(b));
    QVERIFY(r.similarity > 0.0 && r.similarity <= 100.0);
    QVERIFY(!r.classification.isEmpty());

    // sem ano, API e profundidade e com status pendente, so o tipo conta
    Oil x, y;
    x.setType(QStringLiteral("Óleo cru"));
    y.setType(QStringLiteral("Óleo cru"));
    x.setStatus(QStringLiteral("Pendente"));
    y.setStatus(QStringLiteral("Pendente"));
    const ComparisonResult empty = comparison.compareOils(x, y);
    QCOMPARE(empty.criteria, 1);
    QVERIFY(!empty.sufficient);
    QCOMPARE(empty.classification, QStringLiteral("Dados insuficientes"));
    QVERIFY(!empty.differences.contains(QStringLiteral("discoveryYear")));
    QCOMPARE(comparison.findSimilarOils(*m_oils->getOilById(a), 1).first()->name(), QStringLiteral("B"));

    StatisticsService stats;
    const auto all = m_oils->getAllOils();
    QCOMPARE(stats.calculateAPIGravityStats(all).count, 3);
    QCOMPARE(stats.getCountryDistribution(all).value(QStringLiteral("Brazil")), 2);  // grafia canonica

    ClassificationRepository classRepo;
    ClassificationService classification(&classRepo);
    QVERIFY(!classification.suggestCategory(*m_oils->getOilById(a)).isEmpty());
    const QString category = classification.getAvailableCategories().first();
    QVERIFY(classification.classifyOil(a, category, QStringLiteral("ok")));
    QCOMPARE(classification.getClassification(a).category, category);
}

void TestUserWorkflows::exportarCsvJsonPdf()
{
    addOil(QStringLiteral("A"), 20);
    addOil(QStringLiteral("B"), 31);
    ComparisonService comparison(m_oils.get());
    StatisticsService stats;
    ExportService exporter(&comparison, &stats);
    const auto all = m_oils->getAllOils();
    const QString csv = m_dir.filePath(QStringLiteral("a.csv")), json = m_dir.filePath(QStringLiteral("a.json"));
    const QString pdf = m_dir.filePath(QStringLiteral("a.pdf")), rep = m_dir.filePath(QStringLiteral("cmp.pdf"));
    QVERIFY(exporter.exportOilsToCSV(all, csv));
    QVERIFY(exporter.exportOilsToJSON(all, json));
    QVERIFY(exporter.exportOilsToPDF(all, pdf));
    QVERIFY(exporter.exportComparisonReport(*all.at(0), *all.at(1), rep));
    QFile f(csv);
    QVERIFY(f.open(QIODevice::ReadOnly));
    QCOMPARE(QString::fromUtf8(f.readAll()).count(QLatin1Char('\n')) >= 3, true);
    QVERIFY(QFileInfo(pdf).size() > 1000);
    QVERIFY(QFileInfo(rep).size() > 1000);
}

void TestUserWorkflows::pcaEDendrogramaComRazoes()
{
    QVector<int> ids;
    const QList<QList<double>> rows = {{0.50, 0.60, 0.10, 30, 0.7}, {0.52, 0.62, 0.12, 31, 0.71},
        {0.30, 0.90, 0.40, 45, 0.5}, {0.31, 0.92, 0.42, 46, 0.52}, {0.70, 0.40, 0.05, 20, 0.9}};
    for (int i = 0; i < rows.size(); ++i) {
        ids << addOil(QStringLiteral("S%1").arg(i), 20 + i);
        addRatios(ids.last(), rows.at(i));
    }
    PcaService pca(m_geo.get());
    const auto result = pca.computePca(ids);
    QVERIFY2(result.has_value(), qPrintable(pca.lastError()));
    double total = 0;
    for (double v : result->explainedVarianceRatio)
        total += v;
    QVERIFY(std::abs(total - 1.0) < 1e-6);
    HierarchicalClusterService hca(m_geo.get());
    const auto tree = hca.computeClusters(ids);
    QVERIFY2(tree.has_value(), qPrintable(hca.lastError()));
    const QVector<int> k3 = HierarchicalClusterService::cutTree(*tree, 3);
    QCOMPARE(k3.at(0), k3.at(1));  // pares quase iguais no mesmo cluster
    QCOMPARE(k3.at(2), k3.at(3));
    QVERIFY(k3.at(0) != k3.at(2));
}

void TestUserWorkflows::correlacaoPorBiomarcador()
{
    const int base = addOil(QStringLiteral("Base"), 20), near = addOil(QStringLiteral("Perto"), 21),
              far = addOil(QStringLiteral("Longe"), 22);
    addRatios(base, {0.50, 0.60, 0.10});
    addRatios(near, {0.51, 0.61, 0.10});
    addRatios(far, {0.90, 0.20, 0.50});
    CorrelationService correlation(m_geo.get(), m_oils.get());
    const auto ranking = correlation.findCorrelatedOils(base,
        {QStringLiteral("Ts/(Ts+Tm)"), QStringLiteral("H29/H30"), QStringLiteral("Gam/H30")}, QStringLiteral("razão"), 5);
    QVERIFY(ranking.size() >= 2);
    QCOMPARE(ranking.first().oilId, near);
    QVERIFY(ranking.first().oilId != far);
}

void TestUserWorkflows::mesclarBancoExterno()
{
    // banco externo com uma amostra de mesmo nome e uma nova
    const QString external = m_dir.filePath(QStringLiteral("externo.db"));
    cleanup();
    QVERIFY(DatabaseManager::instance().initialize(external));
    {
        OilRepository repo;
        OilService oils(&repo);
        GeochemistryRepository geoRepo;
        GeochemistryService geo(&geoRepo, &repo, &oils);
        for (const QString &name : {QStringLiteral("Comum"), QStringLiteral("Nova")}) {
            Oil o;
            o.setName(name);
            o.setType(QStringLiteral("Óleo cru"));
            o.setStatus(QStringLiteral("Fresco"));
            QVERIFY(oils.addOil(o));
            QVERIFY(geo.registerManualRatio(o.id(), QStringLiteral("t"), QStringLiteral("H29/H30"), 0.5));
        }
    }
    DatabaseManager::instance().close();
    init();
    addOil(QStringLiteral("Comum"), 20);
    MergeService merge;
    const auto preview = merge.previewOils(external);
    QCOMPARE(preview.size(), 2);
    QList<int> ids;
    for (const auto &p : preview)
        ids << p.id;
    const MergeResult result = merge.mergeOils(external, ids);
    QVERIFY2(result.mergedCount == 2, qPrintable(merge.lastError()));
    m_oils->refreshCache();
    QStringList names;
    for (const auto &o : m_oils->getAllOils())
        names << o->name();
    names.sort();
    QCOMPARE(names, (QStringList{QStringLiteral("Comum"), QStringLiteral("Comum (2)"), QStringLiteral("Nova")}));
    QCOMPARE(count(QStringLiteral("SELECT COUNT(*) FROM oil_ratios")), 2);
}

void TestUserWorkflows::gruposEFotos()
{
    const int a = addOil(QStringLiteral("A"), 20), b = addOil(QStringLiteral("B"), 21);
    SampleGroupRepository repo;
    SampleGroupService groups(&repo);
    SampleGroup g;
    g.name = QStringLiteral("Referências");
    g.isReference = true;
    g.oilIds = {a, b};
    QVERIFY(groups.saveGroup(g));
    QCOMPARE(groups.getGroups().size(), 1);
    QVERIFY(!groups.getGroups().first().color.isEmpty());
    SampleGroup duplicate;
    duplicate.name = QStringLiteral("referências");
    QVERIFY(!groups.saveGroup(duplicate));
    QVERIFY(groups.lastError().contains(QStringLiteral("Já existe")));
    QCOMPARE(groups.groupByOil().value(b).name, QStringLiteral("Referências"));
    QImage image(64, 48, QImage::Format_RGB32);
    image.fill(Qt::darkGreen);
    const QString photo = m_dir.filePath(QStringLiteral("foto.jpg"));
    QVERIFY(image.save(photo));
    QVERIFY(groups.addPhoto(a, photo, QStringLiteral("campo")));
    QCOMPARE(groups.getPhotos(a).size(), 1);
    QVERIFY(groups.deleteGroup(groups.getGroups().first().id));
    QCOMPARE(groups.getGroups().size(), 0);
}

void TestUserWorkflows::exportarFiguraDoArtigo()
{
    PlotData data;
    data.groups.append({QStringLiteral("Grupo A"), QColor(Qt::darkGreen), false, {1, 2}});
    data.names = {{1, QStringLiteral("S1")}, {2, QStringLiteral("S2")}};
    data.ratios[1] = {{QStringLiteral("Ant/(Ant+P)"), 0.03}, {QStringLiteral("2-MA/ΣMP"), 0.02}};
    data.ratios[2] = {{QStringLiteral("Ant/(Ant+P)"), 0.40}, {QStringLiteral("2-MA/ΣMP"), 0.21}};
    data.estimated[2] = {QStringLiteral("2-MA/ΣMP")};
    QVERIFY(!ChartTemplates::all().isEmpty());
    for (const FigureSpec &spec : ChartTemplates::all()) {
        if (spec.id != QLatin1String("combustivel") && spec.id != QLatin1String("radar_fig5"))
            continue;
        for (const QString ext : {QStringLiteral("png"), QStringLiteral("svg"), QStringLiteral("pdf")}) {
            const QString path = m_dir.filePath(spec.id + QLatin1Char('.') + ext);
            QVERIFY(FigureExporter::exportToFile(path, QSizeF(900, 700),
                [&](QPainter &p, const QRectF &r) { FigureRenderer::paint(p, r, spec, data); }));
            QVERIFY2(QFileInfo(path).size() > 500, qPrintable(path));
        }
    }
}

QTEST_MAIN(TestUserWorkflows)
#include "tst_UserWorkflows.moc"
