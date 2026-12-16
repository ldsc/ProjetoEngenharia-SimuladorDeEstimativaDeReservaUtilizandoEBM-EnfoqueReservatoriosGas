#!/bin/sh
# Wrapper instalado em /usr/bin/geoforense pelo pacote .deb
# (Empacotamento Linux - 6-Gestao/BDLGQF_Planejamento.md). O binario real e
# as bibliotecas Qt6 embutidas ficam em /opt/geoforense/ (ver
# installer/linux/BundleQtDeps.cmake) pra nao depender - nem colidir - com
# qualquer Qt6 que o sistema ja tenha instalado. Este script so ajusta o
# LD_LIBRARY_PATH pra apontar pra essas bibliotecas embutidas antes de
# chamar o binario de verdade; a resolucao de plugins/recursos do Qt em si
# (platforms, sqldrivers, WebEngine) e feita pelo qt.conf que fica ao lado
# do binario em /opt/geoforense/bin/.
APP_DIR="/opt/geoforense"
export LD_LIBRARY_PATH="$APP_DIR/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
exec "$APP_DIR/bin/BDLGQF" "$@"
