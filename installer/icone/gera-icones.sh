#!/bin/sh
# Gera os PNGs (Linux, tema hicolor) e o .ico (Windows) do icone do
# GeoForense a partir do SVG mestre, que fica nos recursos do programa
# (src/ui/resources/geoforense.svg, tambem usado como icone da janela).
# Rodar de novo so quando o SVG mudar; os arquivos gerados sao versionados.
set -e
DIR=$(cd "$(dirname "$0")" && pwd)
SVG="$DIR/../../4-Execucao-Detalhamento-Construcao-Versao-1/src/ui/resources/geoforense.svg"
for s in 16 24 32 48 64 128 256 512; do
    convert -background none -density 300 "$SVG" -resize "${s}x${s}" "$DIR/geoforense-$s.png"
done
cp "$DIR/geoforense-256.png" "$DIR/geoforense.png"
convert "$DIR/geoforense-16.png" "$DIR/geoforense-24.png" "$DIR/geoforense-32.png" "$DIR/geoforense-48.png" \
    "$DIR/geoforense-64.png" "$DIR/geoforense-128.png" "$DIR/geoforense-256.png" "$DIR/geoforense.ico"
