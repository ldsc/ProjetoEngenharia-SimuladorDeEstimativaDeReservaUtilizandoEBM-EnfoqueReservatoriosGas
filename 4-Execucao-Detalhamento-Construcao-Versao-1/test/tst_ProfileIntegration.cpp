// Integracao automatica dos perfis (out/2026): catalogo de razoes com as
// regras de n.d./n.i. do artigo, normalizacao do nome do equipamento,
// integracao de um FID sintetico, codec do sinal guardado no banco,
// gravacao em lote sem duplicar ao reimportar, migracao 4 -> 5 (tipos
// novos de amostra) e o oleo combustivel com 1-MP n.d. (T02GABZ0724).
#include "BatchImportWorker.h"
#include "BiomarkerRatioCatalog.h"
#include "ChromatogramRunRepository.h"
#include "ChromatogramTrace.h"
#include "CompoundMeasurement.h"
#include "DatabaseManager.h"
#include "FidPeakIntegrator.h"
#include "GeochemistryRepository.h"
#include "Oil.h"
#include "OilOriginClassifier.h"
#include "OilRepository.h"
#include "OilService.h"
#include "ProfileIntegrationService.h"
#include "ProfileReference.h"
#include "SampleNameNormalizer.h"
#include "SignalMath.h"

#include <QHash>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <QtTest>

#include <cmath>

class TestProfileIntegration : public QObject
{
    Q_OBJECT

private slots:
    void cleanup();

    void sinalMatematicaComoNumpy();
    void catalogoSegueRegrasDoArtigo();
    void nomeDoEquipamentoViraCodigo_data();
    void nomeDoEquipamentoViraCodigo();
    void fidSinteticoIntegraAreaConhecida();
    void fidColunaDeslocadaRealinhaPelaSerie();
    void fidPristanoPrefereOPicoSalienteABossaProxima();
    void sinalComprimidoIdaEVolta();
    void gravacaoEmLoteNaoDuplicaAoReimportar();
    void migracaoV4ParaV5AceitaTiposNovos();
    void nomeDaAmostraDizOTipo();
    void combustivelComMetilfenantrenoNdViraEstimativa();
    void origemSugeridaPelosCriteriosDoArtigo();

private:
    static ImportReport relatorioSintetico();

    QTemporaryDir m_dir;
};

void TestProfileIntegration::cleanup()
{
    DatabaseManager::instance().close();
}

void TestProfileIntegration::sinalMatematicaComoNumpy()
{
    QCOMPARE(SignalMath::median({3, 1, 2, 10}), 2.5);
    QCOMPARE(SignalMath::percentile({1, 2, 3, 4, 5}, 10), 1.4);
    QCOMPARE(SignalMath::interp(1.5, {1, 2}, {10, 20}), 15.0);
    QCOMPARE(SignalMath::interp(5, {1, 2}, {10, 20}), 20.0);
    // Savitzky-Golay de 2a ordem preserva uma parabola exatamente, inclusive
    // nas bordas (modo "interp" do scipy).
    QVector<double> y;
    for (int i = 0; i < 40; ++i)
        y.append(0.5 * i * i - 3 * i + 7);
    const QVector<double> s = SignalMath::savgol(y, 15);
    for (int i = 0; i < y.size(); ++i)
        QVERIFY(std::abs(s.at(i) - y.at(i)) < 1e-6);
    const QVector<double> opened = SignalMath::greyOpening({0, 5, 0, 0, 3, 3, 3, 0}, 3);
    QCOMPARE(opened, QVector<double>({0, 0, 0, 0, 3, 3, 3, 0}));
}

void TestProfileIntegration::catalogoSegueRegrasDoArtigo()
{
    QCOMPARE(BiomarkerRatioCatalog::ratios().size(), 97);  // 91 do GC-MS + 6 do FID
    RatioInputs x;
    x.set(QStringLiteral("F1"), QStringLiteral("Ts"), 30);
    x.set(QStringLiteral("F1"), QStringLiteral("Tm"), 0);  // n.d.
    x.set(QStringLiteral("F2"), QStringLiteral("2MP"), 10);
    x.set(QStringLiteral("F2"), QStringLiteral("3MP"), 0);  // n.d.
    // F1: n.d. numa soma conta como 0 -> Ts/(Ts+Tm) = 1
    QCOMPARE(BiomarkerRatioCatalog::find(QStringLiteral("Ts/(Ts+Tm)"))->compute(x), 1.0);
    // n.d. sozinho no denominador -> vazio
    QVERIFY(std::isnan(x.r({QStringLiteral("Ts")}, {QStringLiteral("Tm")})));
    // F2: soma com n.d. fica vazia (29/09/2026)
    QVERIFY(std::isnan(x.s({QStringLiteral("2MP"), QStringLiteral("3MP")}, QStringLiteral("F2"))));
    // composto ausente (n.i.) deixa vazio inclusive em soma
    QVERIFY(std::isnan(x.s({QStringLiteral("Ts"), QStringLiteral("Gam")})));
}

void TestProfileIntegration::nomeDoEquipamentoViraCodigo_data()
{
    QTest::addColumn<QString>("nome");
    QTest::addColumn<QString>("codigo");
    QTest::newRow("FID") << "BR01PIAC040623 OC" << "B01PIAC0623";
    QTest::newRow("MS F1") << "B01-PIAC-0623 F1 SIM" << "B01PIAC0623";
    QTest::newRow("referencia A4") << "A4 F1 SIM" << "COCBC6P1";
    QTest::newRow("fracao in") << "BR01PGAC040623 (IN) OC" << "B01PGAC0623in";
    QTest::newRow("praia trocada") << "TB09GPAC291023 OC" << "T09PGAC1023";
    QTest::newRow("sem convencao") << "Extrato rocha 12 F1 SIM" << "EXTRATOROCHA12";
}

void TestProfileIntegration::nomeDoEquipamentoViraCodigo()
{
    QFETCH(QString, nome);
    QFETCH(QString, codigo);
    QCOMPARE(SampleNameNormalizer::code(nome), codigo);
    QVERIFY(SampleNameNormalizer::isFullScan(QStringLiteral("B01-PIAC-0623 FULSSCAN"), QString()));
    QVERIFY(SampleNameNormalizer::isBlank(QString(), QStringLiteral("Branco010426(1).D")));
}

void TestProfileIntegration::fidSinteticoIntegraAreaConhecida()
{
    // Gaussianas nos tempos do C6P1 sobre linha de base plana com ruido
    // pequeno: area integrada = area analitica (x fator do ChemStation). O
    // padrao interno entra 5x maior, como nas amostras (e' por ele que o
    // integrador corrige o tempo - sem IS dominante, o nC20 seria tomado
    // por IS, igual ao script do artigo).
    Chromatogram c;
    c.isFid = true;
    const double sigma = 0.012, height = 1000;
    for (double t = 3; t < 62; t += 0.00083) {
        double y = 50 + 0.5 * std::sin(t * 997);  // "ruido" deterministico
        for (const FidReferencePeak &p : ProfileReference::fidPeaks())
            y += (p.name == QLatin1String("IS") ? 5 : 1) * height * std::exp(-0.5 * std::pow((t - p.rt) / sigma, 2));
        c.time.append(t);
        c.channels[Chromatogram::kFidChannel].append(y);
    }
    const IntegrationResult r = FidPeakIntegrator::integrate(c);
    const double expected = height * sigma * std::sqrt(2 * M_PI) * 60 * FidPeakIntegrator::kAreaFactor;
    for (const IntegratedCompound &x : r.compounds)
        if (x.name == QLatin1String("nC25") || x.name == QLatin1String("nC30")) {
            QCOMPARE(x.status, IntegratedCompound::Quantified);
            QVERIFY2(std::abs(x.peak.area - expected) / expected < 0.03, qPrintable(QString::number(x.peak.area)));
        } else if (x.name == QLatin1String("nC10")) {
            QCOMPARE(x.status, IntegratedCompound::NotDetected);  // contaminante do solvente
        }
}

void TestProfileIntegration::fidColunaDeslocadaRealinhaPelaSerie()
{
    // Coluna trocada: tudo +0,40 min e escala +0,5%, sem IS (o padrao
    // interno ficaria fora da janela de busca). Pr e Ph tem alturas
    // proprias para conferir que nao foram trocados com nC17/nC18.
    Chromatogram c;
    c.isFid = true;
    const double sigma = 0.012;
    auto moved = [](double rt) { return rt + 0.40 + 0.005 * (rt - 28.0); };
    for (double t = 3; t < 62; t += 0.00083) {
        double y = 50 + 0.5 * std::sin(t * 997);
        for (const FidReferencePeak &p : ProfileReference::fidPeaks()) {
            if (p.name == QLatin1String("IS"))
                continue;
            const double h = p.name == QLatin1String("Pr") ? 3000 : p.name == QLatin1String("Ph") ? 300 : 1000;
            y += h * std::exp(-0.5 * std::pow((t - moved(p.rt)) / sigma, 2));
        }
        c.time.append(t);
        c.channels[Chromatogram::kFidChannel].append(y);
    }
    const IntegrationResult r = FidPeakIntegrator::integrate(c);
    QVERIFY2(!r.warnings.isEmpty() && r.warnings.first().contains(QStringLiteral("coluna")),
        qPrintable(r.warnings.join(QStringLiteral("; "))));
    QHash<QString, PeakFit> peaks;
    for (const IntegratedCompound &x : r.compounds)
        if (x.status == IntegratedCompound::Quantified)
            peaks.insert(x.name, x.peak);
    for (const QString &name : {QStringLiteral("nC15"), QStringLiteral("nC17"), QStringLiteral("Pr"), QStringLiteral("nC18"),
             QStringLiteral("Ph"), QStringLiteral("nC30")}) {
        QVERIFY2(peaks.contains(name), qPrintable(name));
        const double rt = std::find_if(ProfileReference::fidPeaks().begin(), ProfileReference::fidPeaks().end(),
            [&](const FidReferencePeak &p) { return p.name == name; })->rt;
        QVERIFY2(std::abs(peaks.value(name).rt - moved(rt)) < 0.01, qPrintable(name));
    }
    QVERIFY(peaks.value(QStringLiteral("Pr")).height > 2 * peaks.value(QStringLiteral("nC17")).height);
    QVERIFY(peaks.value(QStringLiteral("Ph")).height < 0.5 * peaks.value(QStringLiteral("nC18")).height);
}

void TestProfileIntegration::fidPristanoPrefereOPicoSalienteABossaProxima()
{
    // Caso OFOU1114: o pristano real fica 0,035 min antes do previsto e uma
    // bossa de linha de base 0,036 min depois dele - a bossa estava um fio
    // mais perto do previsto e era a escolhida (area de 2e6 em vez de ~4e7).
    Chromatogram c;
    c.isFid = true;
    const double sigma = 0.012;
    double prRt = 0.0;
    for (const FidReferencePeak &p : ProfileReference::fidPeaks())
        if (p.name == QLatin1String("Pr"))
            prRt = p.rt;
    for (double t = 3; t < 62; t += 0.00083) {
        double y = 50 + 0.5 * std::sin(t * 997);
        for (const FidReferencePeak &p : ProfileReference::fidPeaks()) {
            if (p.name == QLatin1String("Pr"))
                y += 3000 * std::exp(-0.5 * std::pow((t - (prRt - 0.035)) / sigma, 2));
            else
                y += 1000 * std::exp(-0.5 * std::pow((t - p.rt) / sigma, 2));
        }
        y += 150 * std::exp(-0.5 * std::pow((t - (prRt + 0.036)) / sigma, 2));  // bossa
        c.time.append(t);
        c.channels[Chromatogram::kFidChannel].append(y);
    }
    const IntegrationResult r = FidPeakIntegrator::integrate(c);
    const auto pr = std::find_if(r.compounds.begin(), r.compounds.end(),
        [](const IntegratedCompound &x) { return x.name == QLatin1String("Pr"); });
    QVERIFY(pr != r.compounds.end() && pr->status == IntegratedCompound::Quantified);
    QVERIFY2(std::abs(pr->peak.rt - (prRt - 0.035)) < 0.01, qPrintable(QString::number(pr->peak.rt)));
    QVERIFY(pr->peak.height > 2000);
}

void TestProfileIntegration::sinalComprimidoIdaEVolta()
{
    Chromatogram c;
    c.fraction = QStringLiteral("F1");
    for (int i = 0; i < 100; ++i) {
        c.time.append(i * 0.037);
        c.channels[191].append(i * 2.0);
        c.channels[999].append(1.0);  // ion fora da tabela: nao e' guardado
    }
    const auto back = ChromatogramTrace::decode(ChromatogramTrace::encode(c));
    QVERIFY(back.has_value());
    QCOMPARE(back->channels.value(191).value(50), 100.0);
    QVERIFY(!back->channels.contains(999));
}

ImportReport TestProfileIntegration::relatorioSintetico()
{
    ImportedRun run;
    run.run.technique = QStringLiteral("MS");
    run.run.fraction = QStringLiteral("F1");
    run.run.fileName = QStringLiteral("MS2MA1326.D");
    run.run.operatorName = QStringLiteral("Damaris");
    run.run.analysisYear = 2026;
    run.run.acquiredAt = QDateTime(QDate(2012, 9, 4), QTime(23, 0));
    run.run.isSelected = true;
    run.integrated = true;
    for (const auto &[name, area] : {std::pair{"Ts", 30.0}, std::pair{"Tm", 70.0}, std::pair{"H30αβ", 100.0}}) {
        IntegratedCompound x;
        x.name = x.storedName = QString::fromUtf8(name);
        x.family = QStringLiteral("Terpanos (m/z 191)");
        x.status = IntegratedCompound::Quantified;
        x.peak.area = area;
        run.result.compounds.append(x);
    }
    ImportReport report;
    report.samples.append({QStringLiteral("T09PGAC1023"), {run}});
    return report;
}

void TestProfileIntegration::gravacaoEmLoteNaoDuplicaAoReimportar()
{
    QVERIFY(DatabaseManager::instance().initialize(m_dir.filePath(QStringLiteral("lote.db"))));
    OilRepository oils;
    OilService oilService(&oils);
    GeochemistryRepository geo;
    ChromatogramRunRepository runs;
    ProfileIntegrationService service(&oilService, &geo, &runs);
    for (int vez = 0; vez < 2; ++vez) {
        ImportSummary summary;
        QVERIFY2(service.persist(relatorioSintetico(), summary), qPrintable(service.lastError()));
        QCOMPARE(summary.samplesCreated, vez == 0 ? 1 : 0);
    }
    QCOMPARE(oilService.getAllOils().size(), 1);
    const auto oil = oilService.getAllOils().first();
    QCOMPARE(oil->type(), QStringLiteral("Derramado"));
    QCOMPARE(oil->status(), Oil::pendingStatus());
    QCOMPARE(service.getRuns(oil->id()).size(), 1);
    QCOMPARE(service.operatorsByOil().value(oil->id()), QStringList{QStringLiteral("Damaris")});
    QCOMPARE(geo.getCompoundsByOil(oil->id()).size(), 3);  // substituidos, nao somados
    QCOMPARE(geo.getCompoundsByOil(oil->id()).first().category, QStringLiteral("Terpanos (m/z 191)"));
    bool achou = false;
    for (const OilRatio &r : geo.getRatiosByOil(oil->id()))
        if (r.formula == QLatin1String("Ts/(Ts+Tm)")) {
            achou = true;
            QCOMPARE(r.value, 0.3);
            QVERIFY(!r.isManual);
            QCOMPARE(r.name, QStringLiteral("Similaridade (radar/PCA)"));
        }
    QVERIFY(achou);
}

void TestProfileIntegration::migracaoV4ParaV5AceitaTiposNovos()
{
    const QString path = m_dir.filePath(QStringLiteral("v4.db"));
    {
        QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), QStringLiteral("v4"));
        db.setDatabaseName(path);
        QVERIFY(db.open());
        QSqlQuery q(db);
        QVERIFY(q.exec(QStringLiteral("CREATE TABLE oils (id INTEGER PRIMARY KEY AUTOINCREMENT, name TEXT NOT NULL, "
                                      "country TEXT, basin TEXT, formation TEXT, type TEXT NOT NULL, status TEXT NOT NULL, "
                                      "discovery_year INTEGER, depth REAL, api_gravity REAL, latitude REAL, longitude REAL, "
                                      "fid_image BLOB, ms_image BLOB, created_at TEXT, CONSTRAINT oils_type_domain CHECK "
                                      "(type IN ('Natural', 'Derramado')))")));
        QVERIFY(q.exec(QStringLiteral("INSERT INTO oils (name, type, status) VALUES ('A-17', 'Natural', 'Fresco')")));
        QVERIFY(q.exec(QStringLiteral("PRAGMA user_version = 4")));
        db.close();
    }
    QSqlDatabase::removeDatabase(QStringLiteral("v4"));
    QVERIFY(DatabaseManager::instance().initialize(path));
    QSqlQuery q(DatabaseManager::instance().getDatabase());
    QVERIFY(q.exec(QStringLiteral("PRAGMA user_version")) && q.next());
    QCOMPARE(q.value(0).toInt(), DatabaseManager::kCurrentSchemaVersion);
    // "Natural" (schema antigo) virou "Oleo cru" na migracao; tipos novos entram.
    QVERIFY(q.exec(QStringLiteral("SELECT type FROM oils WHERE name = 'A-17'")) && q.next());
    QCOMPARE(q.value(0).toString(), QStringLiteral("Óleo cru"));
    QVERIFY(q.exec(QStringLiteral("INSERT INTO oils (name, type, status) VALUES ('Desem', 'Desemulsificante', 'Pendente')")));
    QVERIFY(q.exec(QStringLiteral("INSERT INTO oils (name, type, status) VALUES ('Extrato', 'Rocha geradora', 'Pendente')")));
    QVERIFY(q.exec(QStringLiteral("SELECT COUNT(*) FROM oils")) && q.next());
    QCOMPARE(q.value(0).toInt(), 3);
    QVERIFY(q.exec(QStringLiteral("SELECT COUNT(*) FROM chromatogram_runs")));
}

void TestProfileIntegration::nomeDaAmostraDizOTipo()
{
    for (const char *n : {"BLENDDM1580359750PPM", "16162D500PPM", "1616DM1580T1000PPM", "BLEND1D1000PPM"})
        QCOMPARE(SampleNameNormalizer::typeFromName(QString::fromLatin1(n)), QStringLiteral("Desemulsificante"));
    QCOMPARE(SampleNameNormalizer::typeFromName(QStringLiteral("OLEOEXTRAIDODAROCHA2")), QStringLiteral("Rocha geradora"));
    QCOMPARE(SampleNameNormalizer::typeFromName(QStringLiteral("CEXISTOTAL")), QStringLiteral("Rocha geradora"));
    for (const char *n : {"TB01PCVBA040123", "TB02PPBA", "TB01TPE251222"})
        QCOMPARE(SampleNameNormalizer::typeFromName(QString::fromLatin1(n)), QStringLiteral("Derramado"));
    for (const char *n : {"TBPFCEP1160925", "COCBC5P1", "10A214D", "OLEOCRU142", "AM02T96D", "OFNV1620"})
        QVERIFY2(SampleNameNormalizer::typeFromName(QString::fromLatin1(n)).isEmpty(), n);
}

// Areas do T02GABZ0724 (MS2MA15726, F2): 1-MP so em traco -> n.d. A
// regra da F2 deixaria 2-MA/ΣMP e (3+2)/(9/4+1)-MP vazias e o combustivel
// sumiria do grafico cru x refinado; entra a estimativa marcada.
void TestProfileIntegration::combustivelComMetilfenantrenoNdViraEstimativa()
{
    QVERIFY(DatabaseManager::instance().initialize(m_dir.filePath(QStringLiteral("combustivel.db"))));
    OilRepository oils;
    OilService oilService(&oils);
    GeochemistryRepository geo;
    ChromatogramRunRepository runs;
    ProfileIntegrationService service(&oilService, &geo, &runs);
    Oil oil;
    oil.setName(QStringLiteral("T02GABZ0724"));
    oil.setType(QStringLiteral("Derramado"));
    oil.setStatus(Oil::pendingStatus());
    QVERIFY2(oilService.addOil(oil), qPrintable(oilService.lastError()));
    const QList<QPair<const char *, double>> areas = {{"P", 354534}, {"Ant", 323119}, {"3MP", 345932},
        {"2MP", 114658}, {"2MA", 204735}, {"9MP", 266638}, {"1MP", 0}};
    for (const auto &a : areas) {
        CompoundMeasurement m;
        m.oilId = oil.id();
        m.compoundName = QString::fromLatin1(a.first);
        m.source = QStringLiteral("MS");
        m.area = a.second;
        QVERIFY(geo.saveCompound(m));
    }
    QVERIFY(service.recalculateRatios(oil.id()) > 0);
    QHash<QString, OilRatio> byFormula;
    for (const OilRatio &r : geo.getRatiosByOil(oil.id()))
        byFormula.insert(r.formula, r);
    const OilRatio ma = byFormula.value(QStringLiteral("2-MA/ΣMP"));
    QVERIFY(ma.name.endsWith(BiomarkerRatioCatalog::estimateSuffix()));
    QVERIFY(std::abs(ma.value - 204735.0 / (204735 + 345932 + 114658 + 266638)) < 1e-9);
    QVERIFY(byFormula.value(QStringLiteral("(3+2)/(9/4+1)-MP")).value > 1.5);
    // razao sem n.d. na soma continua normal, sem marca
    QCOMPARE(byFormula.value(QStringLiteral("Ant/(Ant+P)")).name, BiomarkerRatioCatalog::oilTypePurpose());
    // so as razoes cru x refinado ganham estimativa
    QVERIFY(!byFormula.contains(QStringLiteral("MPI-1")));
    QVERIFY(!service.refinedSignature(oil.id()).isEmpty());
}

// OilOriginClassifier: um caso por classe, com os limiares do artigo do MPB.
void TestProfileIntegration::origemSugeridaPelosCriteriosDoArtigo()
{
    using Kind = OilOriginClassifier::Kind;
    auto ratio = [](const QString &formula, double value) {
        OilRatio r;
        r.formula = formula;
        r.value = value;
        return r;
    };
    // n-alcanos nC_from..nC_to com area dada por weight(carbono), + Pr, nos
    // tempos da referencia (+ drift * carbono: serie irregular se != 0).
    auto fid = [](int from, int to, const std::function<double(int)> &weight, double pristane, double drift = 0.0) {
        QHash<QString, double> rt;
        for (const FidReferencePeak &ref : ProfileReference::fidPeaks())
            rt.insert(ref.name, ref.rt);
        QVector<CompoundMeasurement> list;
        for (int c = from; c <= to; ++c) {
            CompoundMeasurement m;
            m.compoundName = QStringLiteral("nC%1").arg(c);
            m.source = QStringLiteral("FID");
            m.area = weight(c);
            m.retentionTime = rt.value(m.compoundName) + drift * c * (c % 2 ? 1 : -1);
            list << m;
        }
        CompoundMeasurement pr;
        pr.compoundName = QStringLiteral("Pr");
        pr.source = QStringLiteral("FID");
        pr.area = pristane;
        list << pr;
        return list;
    };
    const auto broad = fid(11, 36, [](int) { return 100.0; }, 60.0);

    // Aromaticos acima dos dois limites: combustivel, mesmo com FID de cru.
    auto s = OilOriginClassifier::classify(
        {ratio("Ant/(Ant+P)", 0.48), ratio("2-MA/ΣMP", 0.22), ratio("RES/UCM (FID)", 0.2)}, broad);
    QCOMPARE(s.kind, Kind::Fuel);
    QCOMPARE(s.oilType(), QStringLiteral("Combustível"));
    // So um dos dois aromaticos acima: nao basta (artigo, B02PIAC1023).
    s = OilOriginClassifier::classify({ratio("Ant/(Ant+P)", 0.139), ratio("2-MA/ΣMP", 0.01),
        ratio("RES/UCM (FID)", 0.2), ratio("Pr/nC17 (FID)", 0.6)}, broad);
    QCOMPARE(s.kind, Kind::Crude);

    // Destilado: tudo ate ~nC24, maximo em nC12, RES/UCM alto.
    const auto diesel = fid(9, 26, [](int c) { return c <= 24 ? 1000.0 / c : 1.0; }, 30.0);
    s = OilOriginClassifier::classify({ratio("RES/UCM (FID)", 0.53), ratio("Pr/nC17 (FID)", 0.5)}, diesel);
    QCOMPARE(s.kind, Kind::Fuel);

    // Intemperizado: Pr/nC17 > 1 ou RES/UCM < 0,10.
    s = OilOriginClassifier::classify({ratio("RES/UCM (FID)", 0.2), ratio("Pr/nC17 (FID)", 3.6)}, broad);
    QCOMPARE(s.kind, Kind::Spilled);
    s = OilOriginClassifier::classify({ratio("RES/UCM (FID)", 0.06), ratio("Pr/nC17 (FID)", 0.5)}, broad);
    QCOMPARE(s.oilType(), QStringLiteral("Derramado"));

    // Cru fresco.
    s = OilOriginClassifier::classify({ratio("RES/UCM (FID)", 0.24), ratio("Pr/nC17 (FID)", 0.7)}, broad);
    QCOMPARE(s.kind, Kind::Crude);
    QCOMPARE(s.oilType(), QStringLiteral("Óleo cru"));

    // Sem pristano (padrao de n-alcanos) e sem FID: indeterminado.
    s = OilOriginClassifier::classify({ratio("RES/UCM (FID)", 0.3)}, fid(11, 36, [](int) { return 100.0; }, 0.0));
    QCOMPARE(s.kind, Kind::Undetermined);
    QVERIFY(s.oilType().isEmpty());
    s = OilOriginClassifier::classify({}, {});
    QCOMPARE(s.kind, Kind::Undetermined);

    // Serie irregular (picos vizinhos trocados): Pr/nC17 e "cru" nao valem,
    // mas RES/UCM baixo continua indicando intemperismo.
    const auto shuffled = fid(11, 36, [](int) { return 100.0; }, 60.0, 0.01);
    s = OilOriginClassifier::classify({ratio("RES/UCM (FID)", 0.24), ratio("Pr/nC17 (FID)", 0.7)}, shuffled);
    QCOMPARE(s.kind, Kind::Undetermined);
    s = OilOriginClassifier::classify({ratio("RES/UCM (FID)", 0.24), ratio("Pr/nC17 (FID)", 3.0)}, shuffled);
    QCOMPARE(s.kind, Kind::Undetermined);
    s = OilOriginClassifier::classify({ratio("RES/UCM (FID)", 0.05), ratio("Pr/nC17 (FID)", 0.7)}, shuffled);
    QCOMPARE(s.kind, Kind::Spilled);

    // Padroes analiticos ficam fora da sugestao pelo nome.
    QVERIFY(SampleNameNormalizer::isAnalyticalStandard(QStringLiteral("ANDROSTANO0011MGML")));
    QVERIFY(SampleNameNormalizer::isAnalyticalStandard(QStringLiteral("P05IACEPADRAOin")));
    QVERIFY(!SampleNameNormalizer::isAnalyticalStandard(QStringLiteral("CAMPO5POO1COMPADRO")));
    QVERIFY(!SampleNameNormalizer::isAnalyticalStandard(QStringLiteral("CD06COMPADRAO")));
    QVERIFY(!SampleNameNormalizer::isAnalyticalStandard(QStringLiteral("T02GABZ0724")));
}

QTEST_GUILESS_MAIN(TestProfileIntegration)
#include "tst_ProfileIntegration.moc"
