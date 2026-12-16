cmake_minimum_required(VERSION 3.16)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Sql PrintSupport Svg Charts LinguistTools)

# Eigen3 (header-only, PcaService - Fase 10) - preferencia por
# find_package via pacote do sistema (libeigen3-dev, confirmado disponivel
# via apt nos tres ambientes de CI: build-linux/ubuntu-latest=noble,
# package-linux/ubuntu-22.04=jammy - conferido em packages.ubuntu.com
# antes de escrever qualquer linha de codigo). windows-latest nao tem
# gerenciador de pacote equivalente pronto no runner - CI baixa o tarball
# oficial do Eigen (so headers, sem build) e passa EIGEN3_INCLUDE_DIR
# explicitamente; mesmo fallback serve pra desenvolvimento local sem
# apt/sudo (ver 6-Gestao/BDLGQF_Planejamento.md, Fase 10).
find_package(Eigen3 3.3 QUIET NO_MODULE)
if(TARGET Eigen3::Eigen)
    message(STATUS "BDLGQF: Eigen3 encontrado via find_package (pacote do sistema).")
elseif(DEFINED EIGEN3_INCLUDE_DIR)
    message(STATUS "BDLGQF: Eigen3 nao encontrado via find_package - usando EIGEN3_INCLUDE_DIR=${EIGEN3_INCLUDE_DIR}")
    add_library(Eigen3::Eigen INTERFACE IMPORTED)
    set_target_properties(Eigen3::Eigen PROPERTIES INTERFACE_INCLUDE_DIRECTORIES "${EIGEN3_INCLUDE_DIR}")
else()
    message(FATAL_ERROR "Eigen3 nao encontrado. Instale libeigen3-dev (Linux) ou "
        "defina -DEIGEN3_INCLUDE_DIR=<caminho para a pasta com Eigen/> (Windows/outros).")
endif()

# WebMapView (mapa online, Fase 6) e opcional de verdade: QtWebEngine e a
# dependencia mais pesada do projeto (Chromium embutido). Sem REQUIRED -
# se nao encontrar, o build segue normalmente so com StaticMapView
# (offline, sempre disponivel). Network e usado so pra checar
# conectividade em tempo de execucao antes de escolher WebMapView - so
# faz sentido linkar se o WebEngine tambem existir.
find_package(Qt6 COMPONENTS WebEngineWidgets Network)

add_executable(BDLGQF
    main.cpp
    core/ClassificationResult.h
    core/BatchImportWorker.cpp
    core/BatchImportWorker.h
    core/BiomarkerRatioCatalog.cpp
    core/BiomarkerRatioCatalog.h
    core/BiomarkerRatioCatalogSimilarity.cpp
    core/BiomarkerRatioCatalogSource.cpp
    core/BiomarkerRatioCatalogWeathering.cpp
    core/Chromatogram.h
    core/ChromatogramRun.h
    core/ChromatogramTrace.cpp
    core/ChromatogramTrace.h
    core/FidPeakIntegrator.cpp
    core/FidPeakIntegrator.h
    core/FidPeakIntegratorEnvelope.cpp
    core/FidPeakIntegratorAlignment.cpp
    core/IntegratedCompound.h
    core/MsPeakIntegrator.cpp
    core/MsPeakIntegrator.h
    core/MsPeakIntegratorAlignment.cpp
    core/MsPeakIntegratorClassify.cpp
    core/ProfileIntegrationService.cpp
    core/ReferenceLibrary.cpp
    core/ReferenceLibrary.h
    core/ReferenceLibraryService.cpp
    core/ReferenceLibraryService.h
    core/OriginSearchService.cpp
    core/OriginSearchService.h
    core/ProfileIntegrationService.h
    core/ProfileIntegrationServiceRatio.cpp
    core/ProfileReference.cpp
    core/ProfileReference.h
    core/ProfileReferenceMs.cpp
    core/SampleGroup.h
    core/SampleGroupService.cpp
    core/SampleGroupService.h
    core/SampleNameNormalizer.cpp
    core/SampleNameNormalizer.h
    core/ClassificationService.cpp
    core/ClassificationService.h
    core/ComparisonResult.h
    core/ComparisonService.cpp
    core/ComparisonService.h
    core/CompoundMeasurement.h
    core/CorrelationResult.h
    core/CorrelationService.cpp
    core/CorrelationService.h
    core/ExportService.cpp
    core/ExportServiceMapping.cpp
    core/ExportServicePdf.cpp
    core/ExportService.h
    core/GeochemistryService.cpp
    core/GeochemistryServiceFormula.cpp
    core/GeochemistryServiceRatio.cpp
    core/GeochemistryService.h
    core/HierarchicalClusterResult.h
    core/HierarchicalClusterService.cpp
    core/HierarchicalClusterService.h
    core/Oil.cpp
    core/Oil.h
    core/OilFilter.cpp
    core/OilOriginClassifier.cpp
    core/OilOriginClassifier.h
    core/OilFilter.h
    core/OilRatio.h
    core/OilService.cpp
    core/OilServiceQuery.cpp
    core/OilService.h
    core/MultivariateMatrixBuilder.cpp
    core/MultivariateMatrixBuilder.h
    core/PcaResult.h
    core/PcaService.cpp
    core/PcaService.h
    core/StatisticsData.h
    core/StatisticsService.cpp
    core/StatisticsService.h
    data/ChemStationReader.cpp
    data/ChemStationReader.h
    data/ChemStationReaderMetadata.cpp
    data/ChemStationReaderMs.cpp
    data/ChromatogramRunRepository.cpp
    data/ChromatogramRunRepository.h
    data/SampleGroupRepository.cpp
    data/SampleGroupRepository.h
    data/ClassificationRepository.cpp
    data/ClassificationRepository.h
    data/DatabaseManager.cpp
    data/DatabaseManagerMigration.cpp
    data/DatabaseManagerOilsDomain.cpp
    data/DatabaseManagerLabTables.cpp
    data/DatabaseManager.h
    data/DatabaseBackup.h
    data/DatabaseProfile.h
    data/DatabaseProfileManager.cpp
    data/DatabaseProfileManager.h
    data/GeochemistryRepository.cpp
    data/GeochemistryRepositoryRatio.cpp
    data/GeochemistryRepository.h
    data/MergeOilPreview.h
    data/MergeResult.h
    data/MergeService.cpp
    data/MergeServiceCascade.cpp
    data/MergeService.h
    data/OilRepository.cpp
    data/OilRepositoryMapping.cpp
    data/OilRepository.h
    ui/ChartTemplates.cpp
    ui/ChartTemplates.h
    ui/ChartTemplatesFields.cpp
    ui/ChartsWidget.cpp
    ui/ChartsWidget.h
    ui/ChromatogramGridRenderer.cpp
    ui/ChromatogramGridRenderer.h
    ui/ChromatogramsWidget.cpp
    ui/ChromatogramsWidget.h
    ui/ChromatogramsWidgetData.cpp
    ui/DashboardWidgetLab.cpp
    ui/FigureAxis.h
    ui/FigureExporter.cpp
    ui/FigureExporter.h
    ui/FigureRenderer.cpp
    ui/FigureRenderer.h
    ui/FigureRendererBars.cpp
    ui/FigureRendererRadar.cpp
    ui/FigureRendererScatter.cpp
    ui/FigureSpec.h
    ui/ImportChromatogramsDialog.cpp
    ui/ImportChromatogramsDialogTarget.cpp
    ui/ImportChromatogramsDialog.h
    ui/RatioPlotView.cpp
    ui/RatioPlotView.h
    ui/SampleGroupsDialog.cpp
    ui/OriginSearchDialog.cpp
    ui/OriginSearchDialog.h
    ui/SampleGroupsDialog.h
    ui/AddOilDialog.cpp
    ui/AddOilDialog.h
    ui/ClassificationWidget.cpp
    ui/ClassificationWidgetPanels.cpp
    ui/ClassificationWidget.h
    ui/ComparisonWidget.cpp
    ui/ComparisonWidgetChart.cpp
    ui/ComparisonWidgetSelection.cpp
    ui/ComparisonWidgetTable.cpp
    ui/ComparisonWidget.h
    ui/DendrogramView.cpp
    ui/DendrogramView.h
    ui/CorrelationDialog.cpp
    ui/CorrelationDialog.h
    ui/CorrelationRadarChartView.cpp
    ui/CorrelationRadarChartView.h
    ui/DashboardWidget.cpp
    ui/DashboardWidget.h
    ui/DistributionChartView.cpp
    ui/DistributionChartView.h
    ui/FirstRunDialog.cpp
    ui/FirstRunDialog.h
    ui/GeochemistryTableWidget.cpp
    ui/GeochemistryTableWidgetCorrelation.cpp
    ui/GeochemistryTableWidgetPaste.cpp
    ui/GeochemistryTableWidgetRatio.cpp
    ui/GeochemistryTableWidgetSave.cpp
    ui/GeochemistryTableWidget.h
    ui/LanguageManager.cpp
    ui/LanguageManager.h
    ui/ListSearchFilter.h
    ui/MainWindow.cpp
    ui/MainWindow.h
    ui/MainWindowChrome.cpp
    ui/MainWindowMenuBar.cpp
    ui/MainWindowTools.cpp
    ui/MainWindowTypeReview.cpp
    ui/MainWindowMenuBarLanguage.cpp
    ui/MainWindowRefresh.cpp
    ui/ManageProfilesDialog.cpp
    ui/ManageProfilesDialog.h
    ui/MapView.h
    ui/MapWidget.cpp
    ui/MapWidget.h
    ui/MergeDatabaseDialog.cpp
    ui/MergeDatabaseDialog.h
    ui/MultivariateAnalysisWidget.cpp
    ui/MultivariateAnalysisWidget.h
    ui/MultivariateAnalysisWidgetDendrogram.cpp
    ui/MultivariateAnalysisWidgetPca.cpp
    ui/OilLibraryWidget.cpp
    ui/OilSheetDialog.cpp
    ui/OilSheetDialog.h
    ui/SamplePhotosPanel.cpp
    ui/SamplePhotosPanel.h
    ui/SampleRatiosPanel.cpp
    ui/SampleRatiosPanel.h
    ui/SampleRunsPanel.cpp
    ui/SampleRunsPanel.h
    ui/SampleTraceView.cpp
    ui/SampleTraceView.h
    ui/OilLibraryWidget.h
    ui/PcaScatterChartView.cpp
    ui/PcaScatterChartView.h
    ui/PieChartView.cpp
    ui/PieChartView.h
    ui/ReportsWidget.cpp
    ui/ReportsWidget.h
    ui/StaticMapView.cpp
    ui/StaticMapView.h
    ui/StatisticsWidget.cpp
    ui/StatisticsWidget.h
    ui/StyleManager.cpp
    ui/StyleManager.h
    ui/ThemeManager.cpp
    ui/ThemeManager.h
    ui/WelcomeDialog.cpp
    ui/WelcomeDialogCards.cpp
    ui/WelcomeDialogPanels.cpp
    ui/WelcomeDialog.h
    ui/resources/resources.qrc
    core/dados/dados.qrc
    utils/ExpressionEvaluator.cpp
    utils/ExpressionEvaluator.h
    utils/NumberParser.cpp
    utils/NumberParser.h
    utils/SignalMath.cpp
    utils/SignalMath.h
)

target_include_directories(BDLGQF PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/core
    ${CMAKE_CURRENT_SOURCE_DIR}/data
    ${CMAKE_CURRENT_SOURCE_DIR}/ui
    ${CMAKE_CURRENT_SOURCE_DIR}/utils
)

target_link_libraries(BDLGQF PRIVATE Qt6::Widgets Qt6::Sql Qt6::PrintSupport Qt6::Svg Qt6::Charts Eigen3::Eigen)

# Icone do .exe no Windows (o instalador usa o mesmo .ico - GeoForense.iss).
if(WIN32)
    set(GEOFORENSE_ICO "${CMAKE_CURRENT_SOURCE_DIR}/../../installer/icone/geoforense.ico")
    file(TO_CMAKE_PATH "${GEOFORENSE_ICO}" GEOFORENSE_ICO)
    configure_file(ui/resources/geoforense.rc.in ${CMAKE_CURRENT_BINARY_DIR}/geoforense.rc @ONLY)
    target_sources(BDLGQF PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/geoforense.rc)
endif()

# Fase 11 (Internacionalizacao) - i18n/BDLGQF_en_US.ts e i18n/BDLGQF_es.ts
# sao a fonte de verdade das traducoes, mantidas a mao/via `lupdate` (nao
# geradas por este CMakeLists). qt_add_translations() cuida so da metade
# automatica:
# - lrelease (.ts -> .qm) roda como parte do build normal (alvo com ALL,
#   nao precisa de comando manual) e embute o .qm como recurso Qt
#   (":/i18n/BDLGQF_en_US.qm", ":/i18n/BDLGQF_es.qm", RESOURCE_PREFIX
#   default) - self-contained, sem exigir install() nem copia separada no
#   empacotamento Linux/Windows.
# - lupdate (varre o codigo e atualiza os .ts) fica num alvo a parte
#   (`update_translations`, global, EXCLUDE_FROM_ALL por padrao) - rodar a
#   mao (`cmake --build . --target update_translations`) depois de mudar
#   strings com tr()/QCoreApplication::translate(), nao em todo build.
qt_add_translations(BDLGQF
    TS_FILES i18n/BDLGQF_en_US.ts i18n/BDLGQF_es.ts
)

if(Qt6WebEngineWidgets_FOUND AND Qt6Network_FOUND)
    target_sources(BDLGQF PRIVATE
        ui/WebMapPage.cpp
        ui/WebMapPage.h
        ui/WebMapView.cpp
        ui/WebMapView.h
    )
    target_compile_definitions(BDLGQF PRIVATE HAVE_WEBENGINE)
    target_link_libraries(BDLGQF PRIVATE Qt6::WebEngineWidgets Qt6::Network)
    message(STATUS "BDLGQF: QtWebEngine encontrado - WebMapView (mapa online) habilitado.")
else()
    message(STATUS "BDLGQF: QtWebEngine NAO encontrado - so StaticMapView (mapa offline) disponivel.")
endif()
