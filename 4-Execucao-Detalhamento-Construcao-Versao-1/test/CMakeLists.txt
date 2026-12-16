cmake_minimum_required(VERSION 3.16)

# Testes automatizados (Capitulo 7 da monografia). Rodar com `ctest
# --output-on-failure` a partir do diretorio de build, como ja documentado
# em convencoes do projeto.
#
# Os testes compilam direto os .cpp de que precisam - o alvo BDLGQF e um
# executavel unico, nao ha biblioteca para linkar.

set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets Sql Test)

set(BDLGQF_SRC ${CMAKE_CURRENT_SOURCE_DIR}/../src)

# Dominio + persistencia de Oil, usado pelos dois alvos de teste.
set(BDLGQF_PERSISTENCE_SRC
    ${BDLGQF_SRC}/core/Oil.cpp
    ${BDLGQF_SRC}/data/DatabaseManager.cpp
    ${BDLGQF_SRC}/data/DatabaseManagerMigration.cpp
    ${BDLGQF_SRC}/data/DatabaseManagerOilsDomain.cpp
    ${BDLGQF_SRC}/data/DatabaseManagerLabTables.cpp
    ${BDLGQF_SRC}/data/OilRepository.cpp
    ${BDLGQF_SRC}/data/OilRepositoryMapping.cpp
)

set(BDLGQF_TEST_INCLUDES
    ${BDLGQF_SRC}
    ${BDLGQF_SRC}/core
    ${BDLGQF_SRC}/data
    ${BDLGQF_SRC}/ui
)

# -----------------------------------------------------------------------
# C1 - contrato de persistencia, sem interface e sem Qt Widgets.
# -----------------------------------------------------------------------
add_executable(tst_OilChromatogramPersistence
    tst_OilChromatogramPersistence.cpp
    ${BDLGQF_PERSISTENCE_SRC}
)

target_include_directories(tst_OilChromatogramPersistence PRIVATE ${BDLGQF_TEST_INCLUDES})

target_link_libraries(tst_OilChromatogramPersistence PRIVATE
    Qt6::Core
    Qt6::Sql
    Qt6::Test
)

add_test(NAME OilChromatogramPersistence COMMAND tst_OilChromatogramPersistence)

# -----------------------------------------------------------------------
# C1 - o dialogo de verdade (AddOilDialog::onSaveClicked). Precisa de Qt
# Widgets; o proprio teste forca a plataforma offscreen, entao nao exige
# servidor grafico no CI.
# -----------------------------------------------------------------------
add_executable(tst_AddOilDialogChromatogram
    tst_AddOilDialogChromatogram.cpp
    ${BDLGQF_PERSISTENCE_SRC}
    ${BDLGQF_SRC}/core/OilFilter.cpp
    ${BDLGQF_SRC}/core/OilService.cpp
    ${BDLGQF_SRC}/core/OilServiceQuery.cpp
    ${BDLGQF_SRC}/ui/AddOilDialog.cpp
    ${BDLGQF_SRC}/ui/ThemeManager.cpp
)

target_include_directories(tst_AddOilDialogChromatogram PRIVATE ${BDLGQF_TEST_INCLUDES})

target_link_libraries(tst_AddOilDialogChromatogram PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::Sql
    Qt6::Test
)

add_test(NAME AddOilDialogChromatogram COMMAND tst_AddOilDialogChromatogram)

# -----------------------------------------------------------------------
# C3 - unicidade de (oil_id, formula) em oil_ratios: upsert do repositorio,
# passo de migracao 1 -> 2, e leitura pelos dois consumidores citados no
# achado. MultivariateMatrixBuilder puxa Eigen (so cabecalhos); o
# find_package de src/ e' de outro diretorio, entao repete aqui o mesmo
# esquema com fallback por EIGEN3_INCLUDE_DIR.
# -----------------------------------------------------------------------
find_package(Eigen3 3.3 QUIET NO_MODULE)
if(NOT TARGET Eigen3::Eigen)
    if(DEFINED EIGEN3_INCLUDE_DIR)
        add_library(Eigen3::Eigen INTERFACE IMPORTED)
        set_target_properties(Eigen3::Eigen PROPERTIES
            INTERFACE_INCLUDE_DIRECTORIES "${EIGEN3_INCLUDE_DIR}")
    else()
        message(FATAL_ERROR "Eigen3 nao encontrado para os testes. Instale libeigen3-dev "
            "ou defina -DEIGEN3_INCLUDE_DIR=<caminho para a pasta com Eigen/>.")
    endif()
endif()

add_executable(tst_OilRatioUniqueness
    tst_OilRatioUniqueness.cpp
    ${BDLGQF_PERSISTENCE_SRC}
    ${BDLGQF_SRC}/core/CorrelationService.cpp
    ${BDLGQF_SRC}/core/GeochemistryService.cpp
    ${BDLGQF_SRC}/core/GeochemistryServiceFormula.cpp
    ${BDLGQF_SRC}/core/GeochemistryServiceRatio.cpp
    ${BDLGQF_SRC}/core/MultivariateMatrixBuilder.cpp
    ${BDLGQF_SRC}/core/OilFilter.cpp
    ${BDLGQF_SRC}/core/OilService.cpp
    ${BDLGQF_SRC}/core/OilServiceQuery.cpp
    ${BDLGQF_SRC}/data/GeochemistryRepository.cpp
    ${BDLGQF_SRC}/data/GeochemistryRepositoryRatio.cpp
    ${BDLGQF_SRC}/utils/ExpressionEvaluator.cpp
    ${BDLGQF_SRC}/utils/NumberParser.cpp
)

target_include_directories(tst_OilRatioUniqueness PRIVATE
    ${BDLGQF_TEST_INCLUDES}
    ${BDLGQF_SRC}/utils
)

target_link_libraries(tst_OilRatioUniqueness PRIVATE
    Qt6::Core
    Qt6::Sql
    Qt6::Test
    Eigen3::Eigen
)

add_test(NAME OilRatioUniqueness COMMAND tst_OilRatioUniqueness)

# -----------------------------------------------------------------------
# M2 - indice em compound_measurements(oil_id): banco novo, passo de
# migracao 2 -> 3, e EXPLAIN QUERY PLAN da consulta real por amostra.
# -----------------------------------------------------------------------
add_executable(tst_CompoundMeasurementIndex
    tst_CompoundMeasurementIndex.cpp
    ${BDLGQF_PERSISTENCE_SRC}
)

target_include_directories(tst_CompoundMeasurementIndex PRIVATE ${BDLGQF_TEST_INCLUDES})

target_link_libraries(tst_CompoundMeasurementIndex PRIVATE
    Qt6::Core
    Qt6::Sql
    Qt6::Test
)

add_test(NAME CompoundMeasurementIndex COMMAND tst_CompoundMeasurementIndex)

# -----------------------------------------------------------------------
# C2 - dominio de type/status: Oil::isValid(), CHECK do schema v4, passo de
# migracao 3 -> 4 e validacao do MergeService (sem interface).
# -----------------------------------------------------------------------
add_executable(tst_OilDomain
    tst_OilDomain.cpp
    ${BDLGQF_PERSISTENCE_SRC}
    ${BDLGQF_SRC}/data/MergeService.cpp
    ${BDLGQF_SRC}/data/MergeServiceCascade.cpp
)

target_include_directories(tst_OilDomain PRIVATE ${BDLGQF_TEST_INCLUDES})

target_link_libraries(tst_OilDomain PRIVATE
    Qt6::Core
    Qt6::Sql
    Qt6::Test
)

add_test(NAME OilDomain COMMAND tst_OilDomain)

# -----------------------------------------------------------------------
# C2 - o dialogo de verdade: valor fora da lista preservado nos combos de
# Tipo e Status (offscreen, como tst_AddOilDialogChromatogram).
# -----------------------------------------------------------------------
add_executable(tst_AddOilDialogDomain
    tst_AddOilDialogDomain.cpp
    ${BDLGQF_PERSISTENCE_SRC}
    ${BDLGQF_SRC}/core/OilFilter.cpp
    ${BDLGQF_SRC}/core/OilService.cpp
    ${BDLGQF_SRC}/core/OilServiceQuery.cpp
    ${BDLGQF_SRC}/ui/AddOilDialog.cpp
    ${BDLGQF_SRC}/ui/ThemeManager.cpp
)

target_include_directories(tst_AddOilDialogDomain PRIVATE ${BDLGQF_TEST_INCLUDES})

target_link_libraries(tst_AddOilDialogDomain PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::Sql
    Qt6::Test
)

add_test(NAME AddOilDialogDomain COMMAND tst_AddOilDialogDomain)

# -----------------------------------------------------------------------
# C4 - razao nao finita: registerManualRatio(), guarda de padronizacao de
# MultivariateMatrixBuilder e busca do par mais proximo do dendrograma.
# Eigen3::Eigen ja resolvido acima (alvo do C3).
# -----------------------------------------------------------------------
add_executable(tst_NonFiniteRatio
    tst_NonFiniteRatio.cpp
    ${BDLGQF_PERSISTENCE_SRC}
    ${BDLGQF_SRC}/core/OilFilter.cpp
    ${BDLGQF_SRC}/core/OilService.cpp
    ${BDLGQF_SRC}/core/OilServiceQuery.cpp
    ${BDLGQF_SRC}/core/GeochemistryService.cpp
    ${BDLGQF_SRC}/core/GeochemistryServiceFormula.cpp
    ${BDLGQF_SRC}/core/GeochemistryServiceRatio.cpp
    ${BDLGQF_SRC}/core/HierarchicalClusterService.cpp
    ${BDLGQF_SRC}/core/MultivariateMatrixBuilder.cpp
    ${BDLGQF_SRC}/data/GeochemistryRepository.cpp
    ${BDLGQF_SRC}/data/GeochemistryRepositoryRatio.cpp
    ${BDLGQF_SRC}/utils/ExpressionEvaluator.cpp
    ${BDLGQF_SRC}/utils/NumberParser.cpp
)

target_include_directories(tst_NonFiniteRatio PRIVATE
    ${BDLGQF_TEST_INCLUDES}
    ${BDLGQF_SRC}/utils
)

target_link_libraries(tst_NonFiniteRatio PRIVATE
    Qt6::Core
    Qt6::Sql
    Qt6::Test
    Eigen3::Eigen
)

add_test(NAME NonFiniteRatio COMMAND tst_NonFiniteRatio)

# -----------------------------------------------------------------------
# Ano de descoberta ausente no AddOilDialog: "Nao informado" em vez de 1900,
# e salvar sem mexer nao inventa ano (revisao de usabilidade, item 2).
# -----------------------------------------------------------------------
add_executable(tst_AddOilDialogDiscoveryYear
    tst_AddOilDialogDiscoveryYear.cpp
    ${BDLGQF_PERSISTENCE_SRC}
    ${BDLGQF_SRC}/core/OilFilter.cpp
    ${BDLGQF_SRC}/core/OilService.cpp
    ${BDLGQF_SRC}/core/OilServiceQuery.cpp
    ${BDLGQF_SRC}/ui/AddOilDialog.cpp
    ${BDLGQF_SRC}/ui/ThemeManager.cpp
)

target_include_directories(tst_AddOilDialogDiscoveryYear PRIVATE ${BDLGQF_TEST_INCLUDES})

target_link_libraries(tst_AddOilDialogDiscoveryYear PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::Sql
    Qt6::Test
)

add_test(NAME AddOilDialogDiscoveryYear COMMAND tst_AddOilDialogDiscoveryYear)

# -----------------------------------------------------------------------
# Pais em grafia canonica ("Brasil" x "Brazil", revisao de usabilidade,
# item 1): OilService::canonicalCountry() em addOil/updateOil e
# autocompletar do campo Pais no AddOilDialog.
# -----------------------------------------------------------------------
add_executable(tst_CountryCanonical
    tst_CountryCanonical.cpp
    ${BDLGQF_PERSISTENCE_SRC}
    ${BDLGQF_SRC}/core/OilFilter.cpp
    ${BDLGQF_SRC}/core/OilService.cpp
    ${BDLGQF_SRC}/core/OilServiceQuery.cpp
    ${BDLGQF_SRC}/ui/AddOilDialog.cpp
    ${BDLGQF_SRC}/ui/ThemeManager.cpp
)

target_include_directories(tst_CountryCanonical PRIVATE ${BDLGQF_TEST_INCLUDES})

target_link_libraries(tst_CountryCanonical PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::Sql
    Qt6::Test
)

add_test(NAME CountryCanonical COMMAND tst_CountryCanonical)

# -----------------------------------------------------------------------
# Aba Classificacao reorganizada (revisao de usabilidade, item 3): regras
# da aba preservadas - sugestao nunca aplicada sozinha, pre-carga da
# classificacao existente, notas em varias linhas.
# -----------------------------------------------------------------------
find_package(Qt6 REQUIRED COMPONENTS Charts)

add_executable(tst_ClassificationWidget
    tst_ClassificationWidget.cpp
    ${BDLGQF_PERSISTENCE_SRC}
    ${BDLGQF_SRC}/core/ClassificationService.cpp
    ${BDLGQF_SRC}/core/OilFilter.cpp
    ${BDLGQF_SRC}/core/OilOriginClassifier.cpp
    ${BDLGQF_SRC}/core/OilService.cpp
    ${BDLGQF_SRC}/core/OilServiceQuery.cpp
    ${BDLGQF_SRC}/core/ProfileReference.cpp
    ${BDLGQF_SRC}/core/ProfileReferenceMs.cpp
    ${BDLGQF_SRC}/data/ClassificationRepository.cpp
    ${BDLGQF_SRC}/ui/ClassificationWidget.cpp
    ${BDLGQF_SRC}/ui/ClassificationWidgetPanels.cpp
    ${BDLGQF_SRC}/ui/StyleManager.cpp
    ${BDLGQF_SRC}/ui/ThemeManager.cpp
)

target_include_directories(tst_ClassificationWidget PRIVATE ${BDLGQF_TEST_INCLUDES})

target_link_libraries(tst_ClassificationWidget PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::Sql
    Qt6::Charts
    Qt6::Test
)

add_test(NAME ClassificationWidget COMMAND tst_ClassificationWidget)

# -----------------------------------------------------------------------
# C5 - uma unica recarga do cache de OilService por mutacao. Sobe a
# MainWindow real com as nove abas, entao compila as mesmas fontes do alvo
# BDLGQF (lista lida do proprio alvo, sem duplicar), menos main.cpp e o
# WebMapView (sem HAVE_WEBENGINE - QtWebEngine nao roda offscreen no
# ctest). Conta o SELECT completo via sqlite3_trace_v2 na libsqlite3 que o
# driver QSQLITE carrega - so existe assim no Unix; no Windows o Qt embute o
# SQLite e o alvo nao e' criado.
# -----------------------------------------------------------------------
if(UNIX)
    find_library(BDLGQF_SQLITE3_LIBRARY NAMES sqlite3 libsqlite3.so.0)
endif()

if(BDLGQF_SQLITE3_LIBRARY)
    find_package(Qt6 REQUIRED COMPONENTS PrintSupport Svg Charts)

    get_target_property(BDLGQF_APP_SOURCES BDLGQF SOURCES)
    set(BDLGQF_APP_SOURCES_TESTE "")
    foreach(fonte IN LISTS BDLGQF_APP_SOURCES)
        if(IS_ABSOLUTE "${fonte}" OR fonte STREQUAL "main.cpp" OR fonte MATCHES "WebMap")
            continue()
        endif()
        list(APPEND BDLGQF_APP_SOURCES_TESTE "${BDLGQF_SRC}/${fonte}")
    endforeach()

    add_executable(tst_SingleCacheReload
        tst_SingleCacheReload.cpp
        ${BDLGQF_APP_SOURCES_TESTE}
    )
    set_target_properties(tst_SingleCacheReload PROPERTIES AUTORCC ON)

    target_include_directories(tst_SingleCacheReload PRIVATE
        ${BDLGQF_TEST_INCLUDES}
        ${BDLGQF_SRC}/utils
    )

    target_link_libraries(tst_SingleCacheReload PRIVATE
        Qt6::Widgets
        Qt6::Sql
        Qt6::PrintSupport
        Qt6::Svg
        Qt6::Charts
        Qt6::Test
        Eigen3::Eigen
        ${BDLGQF_SQLITE3_LIBRARY}
    )

    add_test(NAME SingleCacheReload COMMAND tst_SingleCacheReload)
else()
    message(STATUS "BDLGQF testes: libsqlite3 do sistema nao encontrada - tst_SingleCacheReload (C5) nao sera compilado.")
endif()

# -----------------------------------------------------------------------
# Cromatograma anexado pelo Perfil Geoquimico sobrevive a edicao pela
# Biblioteca - GeochemistryService::setOilImage() x cache do OilService
# (mesma classe de bug do C1). Dialogo real, offscreen.
# -----------------------------------------------------------------------
add_executable(tst_ChromatogramAttachCache
    tst_ChromatogramAttachCache.cpp
    ${BDLGQF_PERSISTENCE_SRC}
    ${BDLGQF_SRC}/core/GeochemistryService.cpp
    ${BDLGQF_SRC}/core/GeochemistryServiceFormula.cpp
    ${BDLGQF_SRC}/core/GeochemistryServiceRatio.cpp
    ${BDLGQF_SRC}/core/OilFilter.cpp
    ${BDLGQF_SRC}/core/OilService.cpp
    ${BDLGQF_SRC}/core/OilServiceQuery.cpp
    ${BDLGQF_SRC}/data/GeochemistryRepository.cpp
    ${BDLGQF_SRC}/data/GeochemistryRepositoryRatio.cpp
    ${BDLGQF_SRC}/ui/AddOilDialog.cpp
    ${BDLGQF_SRC}/ui/ThemeManager.cpp
    ${BDLGQF_SRC}/utils/ExpressionEvaluator.cpp
    ${BDLGQF_SRC}/utils/NumberParser.cpp
)

target_include_directories(tst_ChromatogramAttachCache PRIVATE
    ${BDLGQF_TEST_INCLUDES}
    ${BDLGQF_SRC}/utils
)

target_link_libraries(tst_ChromatogramAttachCache PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::Sql
    Qt6::Test
)

add_test(NAME ChromatogramAttachCache COMMAND tst_ChromatogramAttachCache)

# -----------------------------------------------------------------------
# Integracao automatica dos perfis (out/2026): catalogo de razoes, nomes do
# equipamento, FID sintetico, codec do sinal, gravacao em lote e migracao
# 4 -> 5.
# -----------------------------------------------------------------------
add_executable(tst_ProfileIntegration
    tst_ProfileIntegration.cpp
    ${BDLGQF_PERSISTENCE_SRC}
    ${BDLGQF_SRC}/core/BatchImportWorker.cpp
    ${BDLGQF_SRC}/core/BiomarkerRatioCatalog.cpp
    ${BDLGQF_SRC}/core/BiomarkerRatioCatalogSimilarity.cpp
    ${BDLGQF_SRC}/core/BiomarkerRatioCatalogSource.cpp
    ${BDLGQF_SRC}/core/BiomarkerRatioCatalogWeathering.cpp
    ${BDLGQF_SRC}/core/ChromatogramTrace.cpp
    ${BDLGQF_SRC}/core/FidPeakIntegrator.cpp
    ${BDLGQF_SRC}/core/FidPeakIntegratorEnvelope.cpp
    ${BDLGQF_SRC}/core/FidPeakIntegratorAlignment.cpp
    ${BDLGQF_SRC}/core/MsPeakIntegrator.cpp
    ${BDLGQF_SRC}/core/MsPeakIntegratorAlignment.cpp
    ${BDLGQF_SRC}/core/MsPeakIntegratorClassify.cpp
    ${BDLGQF_SRC}/core/OilFilter.cpp
    ${BDLGQF_SRC}/core/OilOriginClassifier.cpp
    ${BDLGQF_SRC}/core/OilService.cpp
    ${BDLGQF_SRC}/core/OilServiceQuery.cpp
    ${BDLGQF_SRC}/core/ProfileIntegrationService.cpp
    ${BDLGQF_SRC}/core/ProfileIntegrationServiceRatio.cpp
    ${BDLGQF_SRC}/core/ProfileReference.cpp
    ${BDLGQF_SRC}/core/ProfileReferenceMs.cpp
    ${BDLGQF_SRC}/core/SampleNameNormalizer.cpp
    ${BDLGQF_SRC}/data/ChemStationReader.cpp
    ${BDLGQF_SRC}/data/ChemStationReaderMetadata.cpp
    ${BDLGQF_SRC}/data/ChemStationReaderMs.cpp
    ${BDLGQF_SRC}/data/ChromatogramRunRepository.cpp
    ${BDLGQF_SRC}/data/GeochemistryRepository.cpp
    ${BDLGQF_SRC}/data/GeochemistryRepositoryRatio.cpp
    ${BDLGQF_SRC}/utils/SignalMath.cpp
)

target_include_directories(tst_ProfileIntegration PRIVATE
    ${BDLGQF_TEST_INCLUDES}
    ${BDLGQF_SRC}/utils
)

target_link_libraries(tst_ProfileIntegration PRIVATE
    Qt6::Core
    Qt6::Sql
    Qt6::Test
)

add_test(NAME ProfileIntegration COMMAND tst_ProfileIntegration)

# -----------------------------------------------------------------------
# Biblioteca de referencia do Biomarker Guide e busca de similaridade e
# origem (out/2026).
# -----------------------------------------------------------------------
qt_add_resources(BDLGQF_DADOS_RCC ${BDLGQF_SRC}/core/dados/dados.qrc)
# Compilado uma vez so: dois alvos com o mesmo qrc_dados.cpp gerado na mesma
# pasta disputavam o arquivo num build paralelo (teste via 0 oleos).
add_library(bdlgqf_dados_rcc OBJECT ${BDLGQF_DADOS_RCC})
target_link_libraries(bdlgqf_dados_rcc PRIVATE Qt6::Core)
add_executable(tst_OriginSearch
    tst_OriginSearch.cpp
    $<TARGET_OBJECTS:bdlgqf_dados_rcc>
    ${BDLGQF_PERSISTENCE_SRC}
    ${BDLGQF_SRC}/core/BiomarkerRatioCatalog.cpp
    ${BDLGQF_SRC}/core/BiomarkerRatioCatalogSimilarity.cpp
    ${BDLGQF_SRC}/core/BiomarkerRatioCatalogSource.cpp
    ${BDLGQF_SRC}/core/BiomarkerRatioCatalogWeathering.cpp
    ${BDLGQF_SRC}/core/GeochemistryService.cpp
    ${BDLGQF_SRC}/core/GeochemistryServiceFormula.cpp
    ${BDLGQF_SRC}/core/GeochemistryServiceRatio.cpp
    ${BDLGQF_SRC}/core/OilFilter.cpp
    ${BDLGQF_SRC}/core/OilService.cpp
    ${BDLGQF_SRC}/core/OilServiceQuery.cpp
    ${BDLGQF_SRC}/core/OriginSearchService.cpp
    ${BDLGQF_SRC}/core/ReferenceLibrary.cpp
    ${BDLGQF_SRC}/core/ReferenceLibraryService.cpp
    ${BDLGQF_SRC}/core/SampleGroupService.cpp
    ${BDLGQF_SRC}/data/GeochemistryRepository.cpp
    ${BDLGQF_SRC}/data/GeochemistryRepositoryRatio.cpp
    ${BDLGQF_SRC}/data/SampleGroupRepository.cpp
    ${BDLGQF_SRC}/utils/ExpressionEvaluator.cpp
    ${BDLGQF_SRC}/utils/NumberParser.cpp
)

target_include_directories(tst_OriginSearch PRIVATE
    ${BDLGQF_TEST_INCLUDES}
    ${BDLGQF_SRC}/utils
)

target_link_libraries(tst_OriginSearch PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Sql
    Qt6::Test
)

add_test(NAME OriginSearch COMMAND tst_OriginSearch)

# -----------------------------------------------------------------------
# Fluxos completos do usuario pela camada de servico (auditoria final,
# out/2026): todo o core/data/utils + o desenho/exportacao das figuras.
# -----------------------------------------------------------------------
find_package(Qt6 REQUIRED COMPONENTS PrintSupport Svg)
file(GLOB BDLGQF_WF_SRC
    ${BDLGQF_SRC}/core/*.cpp
    ${BDLGQF_SRC}/data/*.cpp
    ${BDLGQF_SRC}/utils/*.cpp
)
add_executable(tst_UserWorkflows
    tst_UserWorkflows.cpp
    ${BDLGQF_WF_SRC}
    $<TARGET_OBJECTS:bdlgqf_dados_rcc>
    ${BDLGQF_SRC}/ui/ChartTemplates.cpp
    ${BDLGQF_SRC}/ui/ChartTemplatesFields.cpp
    ${BDLGQF_SRC}/ui/FigureExporter.cpp
    ${BDLGQF_SRC}/ui/FigureRenderer.cpp
    ${BDLGQF_SRC}/ui/FigureRendererBars.cpp
    ${BDLGQF_SRC}/ui/FigureRendererRadar.cpp
    ${BDLGQF_SRC}/ui/FigureRendererScatter.cpp
)
target_include_directories(tst_UserWorkflows PRIVATE ${BDLGQF_TEST_INCLUDES} ${BDLGQF_SRC}/utils)
target_link_libraries(tst_UserWorkflows PRIVATE Qt6::Core Qt6::Gui Qt6::Widgets Qt6::Sql Qt6::Svg Qt6::PrintSupport Qt6::Test Eigen3::Eigen)
add_test(NAME UserWorkflows COMMAND tst_UserWorkflows)
set_tests_properties(UserWorkflows PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
