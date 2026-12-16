cmake_minimum_required(VERSION 3.16)
project(BDLGQF VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# O código-fonte da versão atual vive dentro da estrutura oficial do
# projeto de engenharia (ver README.md). Este CMakeLists.txt na raiz
# apenas delega para lá, para que "cmake .." na raiz do repositório
# funcione sem o desenvolvedor precisar saber o caminho de cor.
add_subdirectory(4-Execucao-Detalhamento-Construcao-Versao-1/src bdlgqf-build)

# Testes automatizados (Capitulo 7 da monografia) - `ctest
# --output-on-failure` a partir do diretorio de build, como ja documentado
# em convencoes do projeto. enable_testing() precisa ficar aqui, no CMakeLists de topo,
# para o ctest enxergar os casos a partir da raiz do build.
enable_testing()
add_subdirectory(4-Execucao-Detalhamento-Construcao-Versao-1/test bdlgqf-test)

# -----------------------------------------------------------------------
# Empacotamento Linux (.deb autocontido) - 6-Gestao/BDLGQF_Planejamento.md.
# Layout "tudo em /opt": binário + bibliotecas Qt6 embutidas em
# /opt/geoforense/, um wrapper em /usr/bin/geoforense ajusta o
# LD_LIBRARY_PATH antes de chamar o binário real (installer/linux/
# geoforense-wrapper.sh), .desktop e ícone vão nos caminhos padrão do
# XDG (/usr/share/...). Evita depender - ou colidir - com qualquer Qt6 que
# o sistema de destino já tenha instalado (a maioria das distros tem).
#
# CPACK_PACKAGING_INSTALL_PREFIX fica "/" porque os DESTINATION abaixo já
# são caminhos completos a partir da raiz do pacote (opt/..., usr/bin,
# usr/share/...) - com o prefixo padrão do CPack DEB (/usr) eles cairiam
# duplicados (ex.: /usr/opt/geoforense).
#
# O grosso do trabalho - decidir exatamente quais .so e plugins Qt6 entram
# no pacote - roda em installer/linux/BundleQtDeps.cmake via install(SCRIPT),
# usando ldd no binário já instalado (não uma lista chutada a mão) mais
# `qmake6 -query` pra achar os plugins/recursos do Qt. Only Linux - Windows
# usa windeployqt + Inno Setup (ver installer/windows/).
# -----------------------------------------------------------------------
if(UNIX AND NOT APPLE)
    install(TARGETS BDLGQF RUNTIME DESTINATION opt/geoforense/bin)

    install(FILES LICENSE licenses/AVISOS-DE-TERCEIROS.md licenses/GPL-3.txt licenses/LGPL-3.txt
            DESTINATION opt/geoforense/licenses)

    install(FILES installer/linux/qt.conf
            DESTINATION opt/geoforense/bin)

    install(PROGRAMS installer/linux/geoforense-wrapper.sh
            DESTINATION usr/bin
            RENAME geoforense)

    # .desktop proprio do .deb: o binario fica em /opt (fora do PATH) e quem
    # esta no PATH e' o wrapper /usr/bin/geoforense. Com o Exec=BDLGQF
    # do .desktop do AppImage, o GNOME escondia o atalho (programa nao
    # achado) e o programa ficava sem icone no menu.
    install(FILES installer/linux/geoforense-deb.desktop
            DESTINATION usr/share/applications
            RENAME geoforense.desktop)

    # Icone (installer/icone, gerado de src/ui/resources/geoforense.svg por
    # gera-icones.sh) em todos os tamanhos do tema hicolor - so o 256 deixava
    # o menu e a barra reduzindo uma imagem grande.
    foreach(tamanho 16 24 32 48 64 128 256 512)
        install(FILES installer/icone/geoforense-${tamanho}.png
                DESTINATION usr/share/icons/hicolor/${tamanho}x${tamanho}/apps
                RENAME geoforense.png)
    endforeach()

    # Roda depois do install(TARGETS BDLGQF) acima - BundleQtDeps.cmake
    # espera o binário já instalado em opt/geoforense/bin/BDLGQF pra
    # rodar ldd nele.
    install(SCRIPT installer/linux/BundleQtDeps.cmake)

    set(CPACK_PACKAGING_INSTALL_PREFIX "/")
    set(CPACK_GENERATOR "DEB")
    set(CPACK_PACKAGE_NAME "geoforense")
    set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
    set(CPACK_PACKAGE_VENDOR "LENEP/UENF - Laboratório de Geoquímica Forense")
    set(CPACK_PACKAGE_CONTACT "igorsouza@lenep.uenf.br")
    set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "GeoForense - geoquímica forense do petróleo (LENEP/UENF)")
    set(CPACK_DEBIAN_PACKAGE_MAINTAINER "LENEP/UENF - Laboratório de Geoquímica Forense <igorsouza@lenep.uenf.br>")
    set(CPACK_DEBIAN_PACKAGE_SECTION "science")
    set(CPACK_DEBIAN_PACKAGE_ARCHITECTURE "amd64")
    set(CPACK_DEBIAN_FILE_NAME "geoforense-${PROJECT_VERSION}-amd64.deb")
    # Autocontido de propósito (bibliotecas Qt6 embutidas) - sem Depends de
    # pacotes Qt6 do sistema.
    set(CPACK_DEBIAN_PACKAGE_DEPENDS "")
    # Nome antigo (GeoBanco Forense, ate out/2026): instalar o geoforense
    # remove o geobanco-forense, sem deixar dois atalhos no menu.
    set(CPACK_DEBIAN_PACKAGE_CONFLICTS "geobanco-forense")
    set(CPACK_DEBIAN_PACKAGE_REPLACES "geobanco-forense")

    include(CPack)
endif()
