// Biblioteca de referencia do Biomarker Guide (53 folhas GeoMark e 65
// amostras de tabelas dos dois volumes, conferidas), correcao dos oleos de Peters et al. 2005 ja gravados com os
// valores deslocados, e busca de similaridade/origem (out/2026).
#include "DatabaseManager.h"
#include "GeochemistryRepository.h"
#include "GeochemistryService.h"
#include "Oil.h"
#include "OilRepository.h"
#include "OilService.h"
#include "OriginSearchService.h"
#include "ReferenceLibrary.h"
#include "ReferenceLibraryService.h"
#include "SampleGroupRepository.h"
#include "SampleGroupService.h"

#include <QTemporaryDir>
#include <QtTest>

#include <cmath>

class TestOriginSearch : public QObject
{
    Q_OBJECT

private slots:
    void init();
    void cleanup();
    void bibliotecaTem53FolhasConferidas();
    void bibliotecaTemAsTabelasDosDoisVolumes();
    void perfisViramFotosPorSinal();
    void bibliotecaSempreNoBanco();
    void atualizarCorrigeRegistroAntigoSemDuplicar();
    void atualizarAchaNomeSemAcento();
    void buscaAchaOleoIgualPrimeiro();
    void origemSoComMaioriaDeBaciaConhecida();

private:
    int addOil(const QString &name, const QString &basin, const QHash<QString, double> &ratios);
    const ReferenceOil &sheet(const QString &field);

    QTemporaryDir m_dir;
    std::unique_ptr<OilRepository> m_repo;
    std::unique_ptr<OilService> m_oils;
    std::unique_ptr<GeochemistryRepository> m_geoRepo;
    std::unique_ptr<GeochemistryService> m_geo;
    std::unique_ptr<SampleGroupRepository> m_groupRepo;
    std::unique_ptr<SampleGroupService> m_groups;
};

void TestOriginSearch::init()
{
    static int n = 0;
    QVERIFY(DatabaseManager::instance().initialize(m_dir.filePath(QStringLiteral("o%1.db").arg(++n))));
    m_repo = std::make_unique<OilRepository>();
    m_oils = std::make_unique<OilService>(m_repo.get());
    m_geoRepo = std::make_unique<GeochemistryRepository>();
    m_geo = std::make_unique<GeochemistryService>(m_geoRepo.get(), m_repo.get(), m_oils.get());
    m_groupRepo = std::make_unique<SampleGroupRepository>();
    m_groups = std::make_unique<SampleGroupService>(m_groupRepo.get());
}

void TestOriginSearch::cleanup()
{
    m_groups.reset();
    m_groupRepo.reset();
    m_geo.reset();
    m_geoRepo.reset();
    m_oils.reset();
    m_repo.reset();
    DatabaseManager::instance().close();
}

int TestOriginSearch::addOil(const QString &name, const QString &basin, const QHash<QString, double> &ratios)
{
    Oil oil;
    oil.setName(name);
    oil.setBasin(basin);
    oil.setCountry(basin.isEmpty() ? QString() : QStringLiteral("Brazil"));
    oil.setType(QStringLiteral("Derramado"));
    oil.setStatus(Oil::pendingStatus());
    if (!m_oils->addOil(oil))
        return -1;
    for (auto it = ratios.constBegin(); it != ratios.constEnd(); ++it)
        m_geo->registerManualRatio(oil.id(), QStringLiteral("teste"), it.key(), it.value());
    return oil.id();
}

const ReferenceOil &TestOriginSearch::sheet(const QString &field)
{
    for (const ReferenceOil &oil : ReferenceLibrary::oils())
        if (oil.field == field)
            return oil;
    return ReferenceLibrary::oils().first();
}

void TestOriginSearch::bibliotecaTem53FolhasConferidas()
{
    QCOMPARE(ReferenceLibrary::oils().size(), 53 + 65);
    int sheets = 0;
    for (const ReferenceOil &oil : ReferenceLibrary::oils()) {
        if (!oil.table.isEmpty())
            continue;
        ++sheets;
        const double sum = oil.ratios.value(QStringLiteral("%C27")) + oil.ratios.value(QStringLiteral("%C28"))
            + oil.ratios.value(QStringLiteral("%C29"));
        QVERIFY2(std::abs(sum - 100.0) < 0.7, qPrintable(oil.name()));
    }
    QCOMPARE(sheets, 53);
    // Raghib (p. 340): o CSV antigo dava API 40,2 e Ts/Tm 0,88 (folha vizinha)
    const ReferenceOil &raghib = sheet(QStringLiteral("Raghib"));
    QCOMPARE(raghib.page, 340);
    QCOMPARE(*raghib.api, 47.3);
    QVERIFY(std::abs(raghib.ratios.value(QStringLiteral("Ts/(Ts+Tm)")) - 2.97 / 3.97) < 1e-9);
    QVERIFY(std::abs(raghib.ratios.value(QStringLiteral("Gam/H30")) - 0.91 * 0.11) < 1e-9);
    QCOMPARE(sheet(QStringLiteral("Garoupa")).basin, QStringLiteral("Campos"));
    QCOMPARE(sheet(QStringLiteral("Candeias")).basin, QStringLiteral("Recôncavo"));
}

// Tabelas com oleos individuais: v. 1 (7.5, 7.6, 10.7) e v. 2 (13.9 +
// 16.2, 14.1 + 14.2), conferidas com o PDF em 09/10/2026.
void TestOriginSearch::bibliotecaTemAsTabelasDosDoisVolumes()
{
    QHash<QString, int> perTable;
    QSet<QString> names;
    for (const ReferenceOil &oil : ReferenceLibrary::oils()) {
        QVERIFY2(!names.contains(oil.name()), qPrintable(oil.name()));
        names.insert(oil.name());
        QVERIFY2(Oil::validTypes().contains(oil.type), qPrintable(oil.name()));
        QVERIFY2(Oil::validStatuses().contains(oil.status), qPrintable(oil.name()));
        QVERIFY(ReferenceLibraryService::isLibraryOil(oil.name()));
        if (!oil.table.isEmpty()) {
            perTable[QStringLiteral("%1/%2").arg(oil.volume).arg(oil.table)]++;
            QVERIFY2(!oil.ratios.isEmpty(), qPrintable(oil.name()));
        }
    }
    QCOMPARE(perTable.value(QStringLiteral("1/7.5")), 16);
    QCOMPARE(perTable.value(QStringLiteral("1/7.6")), 31);
    QCOMPARE(perTable.value(QStringLiteral("1/10.7")), 4);
    QCOMPARE(perTable.value(QStringLiteral("2/13.9; 16.2")), 9);
    QCOMPARE(perTable.value(QStringLiteral("2/16.2")), 1);
    QCOMPARE(perTable.value(QStringLiteral("2/14.1; 14.2")), 4);

    // Monterey 547: %20S 53, %ββ 65, %βα 5,0 (Tab. 16.2); esteranos 41/44/16 (Tab. 13.9)
    const ReferenceOil &m547 = sheet(QStringLiteral("Oil 547"));
    QCOMPARE(m547.volume, 2);
    QCOMPARE(*m547.api, 19.6);
    QCOMPARE(m547.properties.value(QStringLiteral("S (%)")), 3.5);
    QVERIFY(std::abs(m547.ratios.value(QStringLiteral("C29αα 20S/(20S+20R)")) - 0.53) < 1e-12);
    QVERIFY(std::abs(m547.ratios.value(QStringLiteral("C29ββ/(ββ+αα)")) - 0.65) < 1e-12);
    QVERIFY(std::abs(m547.ratios.value(QStringLiteral("M30/H30")) - 5.0 / 95.0) < 1e-12);
    QCOMPARE(m547.ratios.value(QStringLiteral("%C27")), 41.0);
    QCOMPARE(m547.ratios.value(QStringLiteral("Biomarker Guide %PMP")), 27.0);
    QVERIFY(std::abs(*m547.depth - 7125 * 0.3048) < 0.5);
    QCOMPARE(sheet(QStringLiteral("Oil 616")).properties.value(QStringLiteral("S (%)")), 6.7);
    QCOMPARE(sheet(QStringLiteral("Exsudação de superfície")).status, QStringLiteral("Biodegradado"));

    // Republica Tcheca: Lubna-18 sem API ("Insufficient" so no Dolni Lomna-1)
    const ReferenceOil &lubna = sheet(QStringLiteral("Lubna-18"));
    QCOMPARE(*lubna.api, 24.0);
    QVERIFY(!sheet(QStringLiteral("Dolni Lomna-1")).api);
    QCOMPARE(lubna.ratios.value(QStringLiteral("Pr/Ph (FID)")), 1.09);
    QCOMPARE(lubna.ratios.value(QStringLiteral("%C29")), 26.0);
    QVERIFY(!lubna.ratios.contains(QStringLiteral("Pr/nC17 (FID)")));
    QCOMPARE(lubna.properties.value(QStringLiteral("δ13C PDB (‰)")), -26.8);

    // Lachine Canal: derrame x diesel; C7 de Smackover e Sable Island
    QCOMPARE(sheet(QStringLiteral("Derrame de 17/03/1998")).type, QStringLiteral("Derramado"));
    const ReferenceOil &diesel = sheet(QStringLiteral("Diesel da estação de bombeamento"));
    QCOMPARE(diesel.type, QStringLiteral("Combustível"));
    QCOMPARE(diesel.ratios.value(QStringLiteral("ΣC2-D/ΣC2-P")), 0.22);
    QCOMPARE(diesel.ratios.value(QStringLiteral("(3+2)/(9/4+1)-MP")), 1.54);
    const ReferenceOil &stateLine = sheet(QStringLiteral("State Line 5287 m"));
    QCOMPARE(stateLine.ratios.value(QStringLiteral("Biomarker Guide C7 c")), -0.111);
    QCOMPARE(stateLine.ratios.value(QStringLiteral("Biomarker Guide C7 K1")), 4.862);
    QCOMPARE(*sheet(QStringLiteral("Sable Island E-48 DST 4A")).depth, 2194.0);
}

// Perfis recortados do livro (GC, m/z 191, m/z 217) gravados como fotos
// com a marca do sinal; a grade de fotos escolhe a do sinal. Cabecalho das
// folhas: profundidade e LAT/LONG.
void TestOriginSearch::perfisViramFotosPorSinal()
{
    int sheetsWithAll = 0;
    for (const ReferenceOil &oil : ReferenceLibrary::oils())
        if (oil.table.isEmpty() && oil.profiles.size() == 3)
            ++sheetsWithAll;
    QCOMPARE(sheetsWithAll, 53);
    QCOMPARE(sheet(QStringLiteral("Lubna-18")).profiles.size(), 3);
    QCOMPARE(sheet(QStringLiteral("Sable Island E-48 DST 9")).profiles.size(), 1);
    QCOMPARE(sheet(QStringLiteral("Sable Island E-48 DST 2")).profiles.size(), 0);
    QCOMPARE(sheet(QStringLiteral("Sable Island E-48 DST 16")).status, QStringLiteral("Biodegradado"));

    const ReferenceOil &garoupa = sheet(QStringLiteral("Garoupa"));
    QCOMPARE(*garoupa.latitude, -22.3785);
    QCOMPARE(*garoupa.longitude, -40.4115);
    QCOMPARE(*garoupa.depth, 3473.0);
    QVERIFY(!sheet(QStringLiteral("Pachuta Creek")).depth);  // "12984" sem unidade na folha
    QCOMPARE(garoupa.profiles.at(1).caption,
        QStringLiteral("[F1 m/z 191] Terpanos - Biomarker Guide v. 2, Fig. 18.75 (GeoMark)"));

    ReferenceLibraryService service(m_oils.get(), m_geo.get(), m_groups.get());
    LibraryInstallSummary first = service.install();
    QVERIFY2(first.errors.isEmpty(), qPrintable(first.errors.join('\n')));
    QCOMPARE(first.profiles, 53 * 3 + 4 * 3 + 5);
    int garoupaId = -1;
    for (const auto &oil : m_oils->getAllOils())
        if (oil->name() == garoupa.name())
            garoupaId = oil->id();
    QVERIFY(garoupaId > 0);
    const auto stored = m_oils->getOilById(garoupaId);
    QCOMPARE(stored->latitude(), -22.3785);
    QCOMPARE(*stored->depth(), 3473.0);

    // foto do usuario fica; reinstalar troca so as da biblioteca
    QVERIFY(m_groups->addPhoto(garoupaId, garoupa.profiles.first().resource, QStringLiteral("Foto de campo")));
    QCOMPARE(service.install().profiles, first.profiles);
    const QVector<OilPhoto> photos = m_groups->getPhotos(garoupaId);
    QCOMPARE(photos.size(), 4);

    const auto ter = SampleGroupService::photoForTrace(photos, SampleGroupService::traceTag(
        QStringLiteral("MS"), QStringLiteral("F1"), 191));
    QVERIFY(ter && ter->caption.startsWith(QStringLiteral("[F1 m/z 191] Terpanos")));
    QVERIFY(!ter->image.isEmpty());
    const auto gc = SampleGroupService::photoForTrace(photos, SampleGroupService::traceTag(
        QStringLiteral("FID"), QString(), 0));
    QVERIFY(gc && gc->caption.startsWith(QStringLiteral("[FID]")));
    // com perfis marcados, sinal sem perfil (m/z 85) nao mostra outra foto
    QVERIFY(!SampleGroupService::photoForTrace(photos, QStringLiteral("[F1 m/z 85]")));
    // amostra so com fotos de campo: a primeira, como antes
    OilPhoto field;
    field.caption = QStringLiteral("IMG_0001.jpg");
    QCOMPARE(SampleGroupService::photoForTrace({field}, QStringLiteral("[F1 m/z 85]"))->caption, field.caption);
}

// Ao abrir o banco (MainWindow) a biblioteca e' conferida: banco novo
// recebe tudo, a segunda abertura nao regrava nada, oleo apagado volta e
// valor alterado e' corrigido.
void TestOriginSearch::bibliotecaSempreNoBanco()
{
    ReferenceLibraryService service(m_oils.get(), m_geo.get(), m_groups.get());
    LibraryInstallSummary first = service.ensureInstalled();
    QVERIFY2(first.errors.isEmpty(), qPrintable(first.errors.join('\n')));
    QCOMPARE(first.created, 53 + 65);
    LibraryInstallSummary again = service.ensureInstalled();
    QCOMPARE(again.created + again.updated, 0);
    QCOMPARE(again.profiles, 0);

    int garoupaId = -1, lubnaId = -1;
    for (const auto &oil : m_oils->getAllOils()) {
        if (oil->name() == sheet(QStringLiteral("Garoupa")).name())
            garoupaId = oil->id();
        if (oil->name() == sheet(QStringLiteral("Lubna-18")).name())
            lubnaId = oil->id();
    }
    QVERIFY(m_oils->deleteOil(lubnaId));
    for (const OilRatio &r : m_geo->getRatios(garoupaId))
        if (r.formula == QStringLiteral("H29/H30"))
            QVERIFY(m_geo->deleteRatio(r.id));
    // foto do usuario numa amostra da biblioteca nao conta como desatualizada
    QVERIFY(m_groups->addPhoto(garoupaId, sheet(QStringLiteral("Garoupa")).profiles.first().resource,
        QStringLiteral("Foto de campo")));
    LibraryInstallSummary fix = service.ensureInstalled();
    QVERIFY2(fix.errors.isEmpty(), qPrintable(fix.errors.join('\n')));
    QCOMPARE(fix.created, 1);
    QCOMPARE(fix.updated, 1);
    QCOMPARE(m_oils->getAllOils().size(), 53 + 65);
    QCOMPARE(service.ensureInstalled().updated, 0);
    QCOMPARE(m_groups->getPhotos(garoupaId, false).size(), 4);
}

void TestOriginSearch::atualizarCorrigeRegistroAntigoSemDuplicar()
{
    Oil legacy;
    legacy.setName(QStringLiteral("Saudi Arabia - Western Platform (Peters et al. 2005)"));
    legacy.setFormation(QStringLiteral("Unayzah"));
    legacy.setType(QStringLiteral("Óleo cru"));
    legacy.setStatus(QStringLiteral("Fresco"));
    legacy.setApiGravity(40.2);
    QVERIFY(m_oils->addOil(legacy));
    QVERIFY(m_geo->registerManualRatio(legacy.id(), QStringLiteral("C29/H"), QStringLiteral("C29/H"), 0.62));

    ReferenceLibraryService service(m_oils.get(), m_geo.get());
    LibraryInstallSummary first = service.install();
    QVERIFY2(first.errors.isEmpty(), qPrintable(first.errors.join('\n')));
    QCOMPARE(first.updated, 1);
    QCOMPARE(first.created, 52 + 65);
    QCOMPARE(service.install().created, 0);
    QCOMPARE(m_oils->getAllOils().size(), 53 + 65);

    const auto fixed = m_oils->getOilById(legacy.id());
    QCOMPARE(fixed->name(), QStringLiteral("Saudi Arabia - Western Platform, Raghib (Peters et al. 2005)"));
    QCOMPARE(*fixed->apiGravity(), 47.3);
    QHash<QString, double> values;
    for (const OilRatio &r : m_geo->getRatios(legacy.id()))
        values.insert(r.formula, r.value);
    QVERIFY(!values.contains(QStringLiteral("C29/H")));
    QCOMPARE(values.value(QStringLiteral("H29/H30")), 0.48);
}

// A bacia do Candeias saiu do CSV como "Reconcavo"; corrigida para
// "Recôncavo", o oleo ja instalado com o nome sem acento e' atualizado, nao
// duplicado.
void TestOriginSearch::atualizarAchaNomeSemAcento()
{
    Oil old;
    old.setName(QStringLiteral("Brazil - Reconcavo, Candeias (Peters et al. 2005)"));
    old.setBasin(QStringLiteral("Reconcavo"));
    old.setType(QStringLiteral("Óleo cru"));
    old.setStatus(QStringLiteral("Fresco"));
    QVERIFY(m_oils->addOil(old));

    LibraryInstallSummary summary = ReferenceLibraryService(m_oils.get(), m_geo.get()).install();
    QVERIFY2(summary.errors.isEmpty(), qPrintable(summary.errors.join('\n')));
    QCOMPARE(summary.created, 52 + 65);
    QCOMPARE(m_oils->getAllOils().size(), 53 + 65);
    const auto fixed = m_oils->getOilById(old.id());
    QCOMPARE(fixed->basin(), QStringLiteral("Recôncavo"));
    QCOMPARE(fixed->name(), QStringLiteral("Brazil - Recôncavo, Candeias (Peters et al. 2005)"));
}

void TestOriginSearch::buscaAchaOleoIgualPrimeiro()
{
    ReferenceLibraryService(m_oils.get(), m_geo.get()).install();
    const ReferenceOil &garoupa = sheet(QStringLiteral("Garoupa"));
    QHash<QString, double> query;
    for (const QString &name : ReferenceLibrary::comparableRatios())
        query.insert(name, garoupa.ratios.value(name));
    const int id = addOil(QStringLiteral("Amostra igual a Garoupa"), QString(), query);
    QVERIFY(id > 0);
    OriginSearchService search(m_oils.get(), m_geo.get());
    const OriginSearchResult result = search.search(id);
    QVERIFY2(result.error.isEmpty(), qPrintable(result.error));
    QCOMPARE(result.matches.first().name, garoupa.name());
    QVERIFY(result.matches.first().r > 0.999);
    QVERIFY(result.matches.first().libraryOil);
    QCOMPARE(result.matches.first().ratioCount, ReferenceLibrary::comparableRatios().size());
    // amostra sem razao de similaridade: mensagem, nao lista vazia muda
    const int empty = addOil(QStringLiteral("Sem razoes"), QString(), {});
    QVERIFY(!search.search(empty).error.isEmpty());
}

void TestOriginSearch::origemSoComMaioriaDeBaciaConhecida()
{
    ReferenceLibraryService(m_oils.get(), m_geo.get()).install();
    const ReferenceOil &garoupa = sheet(QStringLiteral("Garoupa"));
    QHash<QString, double> base;
    for (const QString &name : ReferenceLibrary::comparableRatios())
        base.insert(name, garoupa.ratios.value(name));
    const int query = addOil(QStringLiteral("Mancha"), QString(), base);
    OriginSearchService search(m_oils.get(), m_geo.get());
    // so um vizinho de bacia conhecida (o proprio Garoupa): nao indica origem
    QVERIFY(search.search(query).suggestion.contains(QStringLiteral("não indicada")));
    // mais dois oleos de Campos quase iguais: maioria -> indica Campos
    for (int k = 1; k <= 2; ++k) {
        QHash<QString, double> v = base;
        for (auto it = v.begin(); it != v.end(); ++it)
            it.value() *= 1.0 + 0.01 * k;
        QVERIFY(addOil(QStringLiteral("Campos %1").arg(k), QStringLiteral("Campos"), v) > 0);
    }
    QVERIFY(search.search(query).suggestion.contains(QStringLiteral("Campos (Brazil)")));
}

QTEST_GUILESS_MAIN(TestOriginSearch)
#include "tst_OriginSearch.moc"
