#ifndef FIGURESPEC_H
#define FIGURESPEC_H

#include <QColor>
#include <QHash>
#include <QSet>
#include <QPointF>
#include <QString>
#include <QStringList>
#include <QVector>
#include <optional>

// Descricao declarativa das figuras da aba "Graficos" (FigureRenderer
// desenha; ChartTemplates monta as do artigo). Nada aqui toca no banco.

// Elemento de fundo de um painel, em coordenadas dos dados: campos da
// literatura (curvas lidas das figuras de referencia), limiares, faixas e
// rotulos - os mesmos de graficos_razoes.py/make_fig_fontes.py do artigo.
struct PlotDecoration
{
    enum Kind { Curve, HLine, VLine, HBand, VBand, Rect, FilledRect, Text, Arrow, Polyline };
    Kind kind = Text;
    QVector<QPointF> points;   // Curve/Polyline/Arrow: pontos; Rect/FilledRect: canto min e max
    double a = 0.0;            // HLine/VLine: posicao; HBand/VBand: inicio
    double b = 0.0;            // HBand/VBand: fim
    QString text;
    QColor color = QColor(110, 110, 110);
    bool dashed = false;
};

struct PanelSpec
{
    enum Kind { Scatter, Ternary, Radar, RadarPerGroup, BarsBySample, StripByGroup };
    Kind kind = Scatter;
    QString title;
    QString x, y;              // nomes das razoes (catalogo) - Scatter, BarsBySample (y), StripByGroup (y)
    QString xLabel, yLabel;
    bool logX = false, logY = false;
    std::optional<double> xMin, xMax, yMin, yMax;
    QStringList axes;          // Radar: razoes; Ternary: 3 razoes (topo, esquerda, direita)
    QStringList axisLabels;    // Ternary: rotulos dos vertices
    double scale = 1.0;        // multiplica o valor (ex.: indice de gamacerana = 100 x Gam/H30)
    bool referenceBand = false; // StripByGroup: faixa cinza das referencias
    QVector<PlotDecoration> decorations;
};

struct FigureSpec
{
    QString id;
    QString title;
    QString category;
    QString description;
    int columns = 2;
    QVector<PanelSpec> panels;
};

struct PlotGroupData
{
    QString name;
    QColor color;
    bool isReference = false;
    QVector<int> oilIds;
};

// Dados de uma figura: grupos (na ordem da legenda), nomes das amostras e
// as razoes de cada uma (formula -> valor, de oil_ratios).
struct PlotData
{
    QVector<PlotGroupData> groups;
    QHash<int, QString> names;
    QHash<int, QHash<QString, double>> ratios;
    // Razoes gravadas como estimativa (n.d. = 0 na soma) - ponto vazado.
    QHash<int, QSet<QString>> estimated;
    bool showLabels = false;

    // Valor da razao; NaN se a amostra nao tiver. Entende tambem as
    // derivadas usadas em figuras do artigo: "Ts/Tm" (de Ts/(Ts+Tm)).
    double value(int oilId, const QString &ratio) const;
};

#endif // FIGURESPEC_H
