#ifndef FIGURERENDERER_H
#define FIGURERENDERER_H

#include "FigureSpec.h"

#include <QRectF>
#include <QSizeF>

class QPainter;

// Desenha uma FigureSpec com QPainter - a mesma rotina serve a tela
// (RatioPlotView) e a exportacao em PNG/SVG/PDF (FigureExporter), entao o
// que se ve e' o que sai no arquivo. Estilo das figuras do artigo: grupos
// por cor e forma (circulo, quadrado, triangulo...), grupos de referencia
// em losango preto e, no radar, linha tracejada; campos da literatura em
// cinza no fundo; letra do painel no canto ("(a)").
//
// Tamanhos (fonte, marcador, linha) escalam com a largura do retangulo
// (unit = largura/900), para a exportacao em alta resolucao sair igual.
// Funcoes estaticas sem estado - divididas em FigureRendererScatter.cpp
// (dispersao e eixos), FigureRendererRadar.cpp (radar e ternario) e
// FigureRendererBars.cpp (barras e faixas por grupo).
class FigureRenderer
{
public:
    static void paint(QPainter &painter, const QRectF &rect, const FigureSpec &spec, const PlotData &data);

    // Pontos usados por grupo (marcador) - tambem na legenda.
    static void drawMarker(QPainter &painter, const QPointF &center, double size, int shape, const QColor &color,
        bool hollow = false);
    static int markerShape(const PlotData &data, int groupIndex);
    // Quantos paineis a figura vai ter (RadarPerGroup vira um por grupo) -
    // usado para dimensionar a exportacao.
    static int cellCount(const FigureSpec &spec, const PlotData &data);
    // Tamanho "natural" da figura (o da exportacao) - a aba Graficos
    // desenha nessa mesma proporcao, escalada, para a tela sair igual ao
    // arquivo.
    static QSizeF naturalSize(const FigureSpec &spec, const PlotData &data);

private:
    static void paintPanel(QPainter &painter, const QRectF &rect, const PanelSpec &panel, const PlotData &data,
        double unit, int focusGroup);
    static void paintScatter(QPainter &painter, const QRectF &rect, const PanelSpec &panel, const PlotData &data,
        double unit);
    static void paintTernary(QPainter &painter, const QRectF &rect, const PanelSpec &panel, const PlotData &data,
        double unit);
    static void paintRadar(QPainter &painter, const QRectF &rect, const PanelSpec &panel, const PlotData &data,
        double unit, int focusGroup);
    static void paintBars(QPainter &painter, const QRectF &rect, const PanelSpec &panel, const PlotData &data,
        double unit);
    static void paintStrip(QPainter &painter, const QRectF &rect, const PanelSpec &panel, const PlotData &data,
        double unit);
    static void paintLegend(QPainter &painter, const QRectF &rect, const PlotData &data, double unit, bool lines);
};

#endif // FIGURERENDERER_H
