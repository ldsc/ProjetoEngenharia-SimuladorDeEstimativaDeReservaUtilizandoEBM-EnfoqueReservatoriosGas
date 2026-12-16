# Empacotamento Linux (.deb autocontido) - roda em tempo de "cmake --install"
# (inclusive durante um "cpack", que faz install antes de empacotar), depois
# que o binario BDLGQF ja foi instalado em
# ${CMAKE_INSTALL_PREFIX}/opt/geoforense/bin/BDLGQF pelo install(TARGETS)
# no CMakeLists.txt da raiz.
#
# Identifica as bibliotecas Qt6 (e dependencias transitivas) de verdade
# necessarias rodando ldd - nao uma lista chutada a mao. Importante: nao
# basta rodar ldd so no binario principal - os plugins do Qt (platforms/
# sqldrivers/etc, carregados via QPluginLoader em tempo de execucao, entao
# nao aparecem no ldd do binario) podem ter dependencias proprias que o
# binario principal nao usa diretamente. Por isso o fechamento abaixo roda
# ldd de novo em cada arquivo que entra no pacote (binario, plugins,
# QtWebEngineProcess) e repete ate nao achar mais nada novo pra copiar.
#
# A lista de bibliotecas "core do sistema" abaixo (glibc, libstdc++, etc.)
# fica de fora de proposito - fica por conta do sistema de destino, mesma
# convencao usada pelo linuxdeploy (ver excludelist do projeto AppImage) e
# confirmada no log real do linuxdeploy-plugin-qt rodado nesta mesma sessao
# ("Skipping deployment of blacklisted library ...").

# $ENV{DESTDIR} importa tanto quanto CMAKE_INSTALL_PREFIX aqui: um "cpack"
# roda o install com a variavel de ambiente DESTDIR apontando pro diretorio
# de staging do pacote (CMAKE_INSTALL_PREFIX continua com o valor normal,
# tipo /usr/local) - e as regras install(TARGETS/FILES/PROGRAMS) geradas
# pelo proprio CMake ja prependem $ENV{DESTDIR} automaticamente. Como este
# script roda fora dessas regras (install(SCRIPT)), precisa fazer o mesmo
# prepend a mao, senao acaba lendo/escrevendo no caminho real do sistema
# em vez do staging.
set(GEOBANCO_APP_PREFIX "$ENV{DESTDIR}${CMAKE_INSTALL_PREFIX}/opt/geoforense")
set(GEOBANCO_BIN "${GEOBANCO_APP_PREFIX}/bin/BDLGQF")

if(NOT EXISTS "${GEOBANCO_BIN}")
    message(FATAL_ERROR "BundleQtDeps.cmake: binario nao encontrado em ${GEOBANCO_BIN} - install(TARGETS BDLGQF) rodou antes deste script?")
endif()

set(GEOBANCO_SYSTEM_LIB_BLACKLIST
    linux-vdso.so.1
    ld-linux-x86-64.so.2
    libc.so.6
    libm.so.6
    libdl.so.2
    librt.so.1
    libpthread.so.0
    libgcc_s.so.1
    libstdc++.so.6
    libz.so.1
)

find_program(GEOBANCO_LDD_EXECUTABLE ldd)
if(NOT GEOBANCO_LDD_EXECUTABLE)
    message(FATAL_ERROR "BundleQtDeps.cmake: comando 'ldd' nao encontrado - necessario pra identificar as bibliotecas Qt6 de verdade usadas pelo binario.")
endif()

file(MAKE_DIRECTORY "${GEOBANCO_APP_PREFIX}/lib")

# Roda ldd em ${ARG_PATH} e copia (com FOLLOW_SYMLINK_CHAIN - no Debian/
# Ubuntu /usr/lib/.../libFoo.so.N e quase sempre symlink pra
# libFoo.so.N.M.P, sem seguir a cadeia o pacote fica com link quebrado,
# confirmado rodando isto sem a flag numa primeira tentativa) qualquer
# dependencia ainda nao presente em lib/. Retorna, em GEOBANCO_NEW_LIBS,
# quantas bibliotecas novas foram copiadas nesta chamada.
function(geobanco_bundle_ldd_deps ARG_PATH)
    execute_process(
        COMMAND "${GEOBANCO_LDD_EXECUTABLE}" "${ARG_PATH}"
        OUTPUT_VARIABLE LDD_OUTPUT
        RESULT_VARIABLE LDD_RESULT
        ERROR_QUIET
    )
    set(NEW_COUNT 0)
    if(LDD_RESULT EQUAL 0)
        string(REPLACE "\n" ";" LDD_LINES "${LDD_OUTPUT}")
        foreach(LDD_LINE ${LDD_LINES})
            # Formato tipico: "        libQt6Core.so.6 => /usr/lib/x86_64-linux-gnu/libQt6Core.so.6 (0x00007f...)"
            string(REGEX MATCH "^[ \t]*([^ ]+) => (/[^ ]+)" LDD_MATCH "${LDD_LINE}")
            if(CMAKE_MATCH_2)
                set(LIB_NAME "${CMAKE_MATCH_1}")
                set(LIB_PATH "${CMAKE_MATCH_2}")
                list(FIND GEOBANCO_SYSTEM_LIB_BLACKLIST "${LIB_NAME}" BLACKLIST_IDX)
                if(BLACKLIST_IDX EQUAL -1 AND NOT EXISTS "${GEOBANCO_APP_PREFIX}/lib/${LIB_NAME}")
                    file(COPY "${LIB_PATH}" DESTINATION "${GEOBANCO_APP_PREFIX}/lib" FOLLOW_SYMLINK_CHAIN)
                    math(EXPR NEW_COUNT "${NEW_COUNT} + 1")
                endif()
            endif()
        endforeach()
    endif()
    set(GEOBANCO_NEW_LIBS ${NEW_COUNT} PARENT_SCOPE)
endfunction()

geobanco_bundle_ldd_deps("${GEOBANCO_BIN}")
message(STATUS "BundleQtDeps.cmake: bibliotecas do binario principal resolvidas via ldd (sistema/glibc excluido de proposito)")

# --- Plugins do Qt (nao aparecem no ldd do binario - carregados via
# QPluginLoader em tempo de execucao) ---
find_program(GEOBANCO_QMAKE_EXECUTABLE NAMES qmake6 qmake)
if(NOT GEOBANCO_QMAKE_EXECUTABLE)
    message(FATAL_ERROR "BundleQtDeps.cmake: qmake6/qmake nao encontrado - necessario pra localizar os plugins e recursos do Qt6.")
endif()

function(geobanco_qmake_query VAR_NAME QUERY_KEY)
    execute_process(
        COMMAND "${GEOBANCO_QMAKE_EXECUTABLE}" -query "${QUERY_KEY}"
        OUTPUT_VARIABLE GEOBANCO_QUERY_OUT
        OUTPUT_STRIP_TRAILING_WHITESPACE
    )
    set(${VAR_NAME} "${GEOBANCO_QUERY_OUT}" PARENT_SCOPE)
endfunction()

geobanco_qmake_query(GEOBANCO_QT_PLUGINS QT_INSTALL_PLUGINS)
geobanco_qmake_query(GEOBANCO_QT_LIBEXECS QT_INSTALL_LIBEXECS)
geobanco_qmake_query(GEOBANCO_QT_TRANSLATIONS QT_INSTALL_TRANSLATIONS)
geobanco_qmake_query(GEOBANCO_QT_DATA QT_INSTALL_DATA)

# Subpastas de plugin que este binario realmente usa - mesma lista
# confirmada no AppDir gerado pelo linuxdeploy-plugin-qt nesta sessao
# (platforms=xcb obrigatorio pra abrir janela, sqldrivers=sqlite obrigatorio
# pro DatabaseManager, as demais sao dependencias transitivas dos modulos
# Gui/Network/PrintSupport/Positioning que o Qt insiste em poder carregar).
set(GEOBANCO_PLUGIN_SUBDIRS
    iconengines
    imageformats
    networkinformation
    platforminputcontexts
    platforms
    position
    printsupport
    sqldrivers
    tls
    xcbglintegrations
)

file(MAKE_DIRECTORY "${GEOBANCO_APP_PREFIX}/plugins")
foreach(GEOBANCO_PLUGIN_SUBDIR ${GEOBANCO_PLUGIN_SUBDIRS})
    set(GEOBANCO_PLUGIN_SRC "${GEOBANCO_QT_PLUGINS}/${GEOBANCO_PLUGIN_SUBDIR}")
    if(IS_DIRECTORY "${GEOBANCO_PLUGIN_SRC}")
        file(COPY "${GEOBANCO_PLUGIN_SRC}" DESTINATION "${GEOBANCO_APP_PREFIX}/plugins")
    endif()
endforeach()
message(STATUS "BundleQtDeps.cmake: plugins Qt6 copiados de ${GEOBANCO_QT_PLUGINS} pra ${GEOBANCO_APP_PREFIX}/plugins")

# --- QtWebEngine (so se HAVE_WEBENGINE estava ativo neste build - detectado
# pela presenca de libQt6WebEngineCore.so.6 entre as bibliotecas copiadas
# acima via ldd, nao chutado) ---
set(GEOBANCO_HAVE_WEBENGINE FALSE)
if(EXISTS "${GEOBANCO_APP_PREFIX}/lib/libQt6WebEngineCore.so.6")
    set(GEOBANCO_HAVE_WEBENGINE TRUE)
    message(STATUS "BundleQtDeps.cmake: libQt6WebEngineCore.so.6 presente - HAVE_WEBENGINE ativo, empacotando QtWebEngineProcess/resources/translations")

    file(MAKE_DIRECTORY "${GEOBANCO_APP_PREFIX}/libexec")
    if(EXISTS "${GEOBANCO_QT_LIBEXECS}/QtWebEngineProcess")
        file(COPY "${GEOBANCO_QT_LIBEXECS}/QtWebEngineProcess" DESTINATION "${GEOBANCO_APP_PREFIX}/libexec")
    else()
        message(FATAL_ERROR "BundleQtDeps.cmake: QtWebEngineProcess nao encontrado em ${GEOBANCO_QT_LIBEXECS} - WebMapView vai falhar em tempo de execucao.")
    endif()

    if(IS_DIRECTORY "${GEOBANCO_QT_DATA}/resources")
        file(COPY "${GEOBANCO_QT_DATA}/resources" DESTINATION "${GEOBANCO_APP_PREFIX}")
    else()
        message(FATAL_ERROR "BundleQtDeps.cmake: pasta resources/ (qtwebengine_resources*.pak) nao encontrada em ${GEOBANCO_QT_DATA} - WebMapView vai falhar em tempo de execucao.")
    endif()

    if(IS_DIRECTORY "${GEOBANCO_QT_TRANSLATIONS}/qtwebengine_locales")
        file(MAKE_DIRECTORY "${GEOBANCO_APP_PREFIX}/translations")
        file(COPY "${GEOBANCO_QT_TRANSLATIONS}/qtwebengine_locales" DESTINATION "${GEOBANCO_APP_PREFIX}/translations")
    else()
        message(FATAL_ERROR "BundleQtDeps.cmake: pasta qtwebengine_locales/ nao encontrada em ${GEOBANCO_QT_TRANSLATIONS} - WebMapView vai falhar em tempo de execucao.")
    endif()
else()
    message(STATUS "BundleQtDeps.cmake: libQt6WebEngineCore.so.6 ausente - HAVE_WEBENGINE nao estava ativo neste build, pulando QtWebEngineProcess/resources/translations.")
endif()

# --- Fechamento transitivo: roda ldd de novo em CADA arquivo que entrou no
# pacote (plugins do Qt e QtWebEngineProcess podem depender de bibliotecas
# que o binario principal nunca referencia diretamente) e repete ate um
# passo inteiro nao copiar nada novo. Sem isso, dependencias exclusivas de
# um plugin (ex.: alguma lib X11 que so o libqxcb.so usa) poderiam ficar de
# fora so por coincidencia de outra dependencia (ex.: o WebEngineCore) ja
# ter trazido a mesma lib nesta build especifica.
set(GEOBANCO_CLOSURE_ROUND 0)
while(1)
    math(EXPR GEOBANCO_CLOSURE_ROUND "${GEOBANCO_CLOSURE_ROUND} + 1")
    set(GEOBANCO_ROUND_NEW 0)

    file(GLOB_RECURSE GEOBANCO_SCAN_TARGETS
        "${GEOBANCO_APP_PREFIX}/lib/*.so*"
        "${GEOBANCO_APP_PREFIX}/plugins/*.so"
    )
    if(GEOBANCO_HAVE_WEBENGINE)
        list(APPEND GEOBANCO_SCAN_TARGETS "${GEOBANCO_APP_PREFIX}/libexec/QtWebEngineProcess")
    endif()

    foreach(GEOBANCO_SCAN_TARGET ${GEOBANCO_SCAN_TARGETS})
        geobanco_bundle_ldd_deps("${GEOBANCO_SCAN_TARGET}")
        math(EXPR GEOBANCO_ROUND_NEW "${GEOBANCO_ROUND_NEW} + ${GEOBANCO_NEW_LIBS}")
    endforeach()

    message(STATUS "BundleQtDeps.cmake: fechamento transitivo, rodada ${GEOBANCO_CLOSURE_ROUND} - ${GEOBANCO_ROUND_NEW} biblioteca(s) nova(s)")
    if(GEOBANCO_ROUND_NEW EQUAL 0)
        break()
    endif()
    if(GEOBANCO_CLOSURE_ROUND GREATER 10)
        message(FATAL_ERROR "BundleQtDeps.cmake: fechamento transitivo nao convergiu em 10 rodadas - algo errado no ldd/glob.")
    endif()
endwhile()

file(GLOB GEOBANCO_FINAL_LIBS "${GEOBANCO_APP_PREFIX}/lib/*")
list(LENGTH GEOBANCO_FINAL_LIBS GEOBANCO_FINAL_LIB_COUNT)
message(STATUS "BundleQtDeps.cmake: total final de ${GEOBANCO_FINAL_LIB_COUNT} arquivos em ${GEOBANCO_APP_PREFIX}/lib")
