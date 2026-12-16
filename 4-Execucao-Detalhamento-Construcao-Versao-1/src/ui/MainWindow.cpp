#include "MainWindow.h"

#include "ChartsWidget.h"
#include "ChromatogramRunRepository.h"
#include "ChromatogramsWidget.h"
#include "ClassificationRepository.h"
#include "ClassificationService.h"
#include "ClassificationWidget.h"
#include "ComparisonService.h"
#include "ComparisonWidget.h"
#include "CorrelationService.h"
#include "DashboardWidget.h"
#include "ExportService.h"
#include "GeochemistryRepository.h"
#include "GeochemistryService.h"
#include "GeochemistryTableWidget.h"
#include "HierarchicalClusterService.h"
#include "MapWidget.h"
#include "MultivariateAnalysisWidget.h"
#include "OilLibraryWidget.h"
#include "OilRepository.h"
#include "OilService.h"
#include "OriginSearchService.h"
#include "PcaService.h"
#include "ProfileIntegrationService.h"
#include "ReferenceLibraryService.h"
#include "SampleGroupRepository.h"
#include "SampleGroupService.h"
#include "ReportsWidget.h"
#include "StatisticsService.h"
#include "StatisticsWidget.h"
#include "StyleManager.h"
#include "WelcomeDialog.h"

#include <QApplication>
#include <QIcon>
#include <QSettings>
#include <QTabWidget>

const QString MainWindow::kShowWelcomeKey = QStringLiteral("ui/showWelcomeOnStartup");

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_repository(std::make_unique<OilRepository>())
    , m_oilService(std::make_unique<OilService>(m_repository.get()))
    , m_comparisonService(std::make_unique<ComparisonService>(m_oilService.get()))
    , m_statisticsService(std::make_unique<StatisticsService>())
    , m_classificationRepository(std::make_unique<ClassificationRepository>())
    , m_classificationService(std::make_unique<ClassificationService>(m_classificationRepository.get()))
    , m_exportService(std::make_unique<ExportService>(m_comparisonService.get(), m_statisticsService.get()))
    , m_geochemistryRepository(std::make_unique<GeochemistryRepository>())
    , m_geochemistryService(std::make_unique<GeochemistryService>(m_geochemistryRepository.get(), m_repository.get(), m_oilService.get()))
    , m_correlationService(std::make_unique<CorrelationService>(m_geochemistryService.get(), m_oilService.get()))
    , m_pcaService(std::make_unique<PcaService>(m_geochemistryService.get()))
    , m_clusterService(std::make_unique<HierarchicalClusterService>(m_geochemistryService.get()))
    , m_runRepository(std::make_unique<ChromatogramRunRepository>())
    , m_integrationService(std::make_unique<ProfileIntegrationService>(m_oilService.get(), m_geochemistryRepository.get(),
          m_runRepository.get()))
    , m_originSearchService(std::make_unique<OriginSearchService>(m_oilService.get(), m_geochemistryService.get()))
    , m_groupRepository(std::make_unique<SampleGroupRepository>())
    , m_groupService(std::make_unique<SampleGroupService>(m_groupRepository.get()))
    , m_tabs(nullptr)
{
    m_integrationService->setSimilarityDescriber(
        [this](const QVector<int> &ids, QHash<int, QString> &types) {
            return m_originSearchService->describeBatch(ids, &types);
        });
    setStyleSheet(StyleManager::styleSheet());
    // Os oleos de referencia do Biomarker Guide vem com o programa: ao abrir
    // o banco, grava os que faltam ou estao desatualizados (antes das abas
    // lerem o banco). Banco novo: ~0,3 s (uma transacao); depois, so confere.
    QApplication::setOverrideCursor(Qt::WaitCursor);
    const LibraryInstallSummary library =
        ReferenceLibraryService(m_oilService.get(), m_geochemistryService.get(), m_groupService.get())
            .ensureInstalled();
    QApplication::restoreOverrideCursor();
    for (const QString &error : library.errors)
        qWarning("Biblioteca de referencia: %s", qPrintable(error));
    setupUi();
}

MainWindow::~MainWindow() = default;

void MainWindow::setupUi()
{
    // Nome tecnico (CMake project(), executavel, repositorio) continua
    // BDLGQF - so o texto visivel pro usuario muda (Fase 9, identidade
    // visual). Icone (geoforense.svg; o selo fica no splash e nas boas-vindas) via ui/resources/resources.qrc
    // (nao um arquivo solto no disco - precisaria existir no caminho de
    // instalacao do usuario, contra a ideia de binario autocontido).
    setWindowTitle(tr("GeoForense"));
    setWindowIcon(QIcon(QStringLiteral(":/geoforense.svg")));
    resize(1024, 768);

    setupMenuBar();

    m_tabs = new QTabWidget(this);
    m_tabs->addTab(
        new DashboardWidget(m_oilService.get(), m_statisticsService.get(), m_integrationService.get(), m_tabs),
        tr("Dashboard"));
    m_tabs->addTab(new OilLibraryWidget(m_oilService.get(), m_geochemistryService.get(), m_integrationService.get(),
                       m_groupService.get(), m_tabs),
        tr("Biblioteca"));
    m_tabs->addTab(
        new ComparisonWidget(m_oilService.get(), m_comparisonService.get(), m_tabs),
        tr("Comparar"));
    m_tabs->addTab(
        new StatisticsWidget(m_oilService.get(), m_statisticsService.get(), m_tabs),
        tr("Estatísticas"));
    auto *classificationTab = new ClassificationWidget(m_oilService.get(), m_classificationService.get(), m_tabs);
    classificationTab->setOriginProvider([this](int oilId) { return m_integrationService->suggestOrigin(oilId); });
    m_tabs->addTab(classificationTab, tr("Classificação"));
    m_tabs->addTab(
        new ReportsWidget(m_oilService.get(), m_exportService.get(), m_tabs),
        tr("Relatórios"));
    auto *geochemistryTab = new GeochemistryTableWidget(
        m_oilService.get(), m_geochemistryService.get(), m_correlationService.get(), m_tabs);
    geochemistryTab->setProfileIntegrationService(m_integrationService.get());
    m_tabs->addTab(geochemistryTab, tr("Perfil Geoquímico"));
    m_tabs->addTab(new MapWidget(m_oilService.get(), m_tabs), tr("Mapa"));
    m_tabs->addTab(
        new MultivariateAnalysisWidget(
            m_oilService.get(), m_pcaService.get(), m_clusterService.get(), m_tabs),
        tr("Análise Multivariada"));
    // Figuras do artigo a partir dos grupos de amostras, e grades de
    // cromatogramas/fotos (importacao em lote, out/2026).
    m_tabs->addTab(new ChartsWidget(m_oilService.get(), m_geochemistryService.get(), m_groupService.get(),
                       m_integrationService.get(), m_pcaService.get(), m_tabs),
        tr("Gráficos"));
    m_tabs->addTab(new ChromatogramsWidget(m_oilService.get(), m_geochemistryService.get(), m_groupService.get(),
                       m_integrationService.get(), m_tabs),
        tr("Cromatogramas"));

    setCentralWidget(m_tabs);
    setupChrome();

    // OilService::oilsChanged() (emitido por addOil/updateOil/deleteOil,
    // OilService.cpp) -> refreshAllTabs() direto - toda aba com refresh()
    // passa a se atualizar sozinha a qualquer mutacao de oleo em QUALQUER
    // aba, nao so numa troca de banco (MainWindowRefresh.cpp). Conectado
    // aqui, depois que m_tabs ja tem todas as abas, senao refreshAllTabs()
    // rodaria sobre um QTabWidget ainda vazio se algo disparasse o sinal
    // antes disso (nao acontece hoje, mas nao custa garantir a ordem).
    connect(m_oilService.get(), &OilService::oilsChanged, this, &MainWindow::refreshAllTabs);
}

void MainWindow::maybeShowWelcomeDialog()
{
    const QSettings settings;
    if (!settings.value(kShowWelcomeKey, true).toBool())
        return;

    // Dialogo modal, dono this - os atalhos so emitem sinal (WelcomeDialog
    // nao conhece m_tabs), a troca de aba acontece aqui, o unico lugar que
    // tem o QTabWidget. Conectado antes de exec() como pedido (Fase 9).
    WelcomeDialog dialog(this);
    connect(&dialog, &WelcomeDialog::openLibraryRequested, this, [this] {
        m_tabs->setCurrentIndex(TabIndexLibrary);
    });
    connect(&dialog, &WelcomeDialog::openComparisonRequested, this, [this] {
        m_tabs->setCurrentIndex(TabIndexComparison);
    });
    dialog.exec();
}
