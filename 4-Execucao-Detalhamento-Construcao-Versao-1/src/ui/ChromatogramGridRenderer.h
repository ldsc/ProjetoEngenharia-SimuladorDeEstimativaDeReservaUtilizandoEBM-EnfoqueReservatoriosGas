#ifndef CHROMATOGRAMGRIDRENDERER_H
#define CHROMATOGRAMGRIDRENDERER_H

#include "Chromatogram.h"

#include <QColor>
#include <QImage>
#include <QPair>
#include <QRectF>
#include <QString>
#include <QVector>

class QPainter;

// Uma celula da grade: amostra, cor do grupo e o sinal (ou a foto).
struct GridEntry
{
    QString name;
    QColor color = Qt::black;
    Chromatogram chromatogram;
    QVector<QPair<double, double>> peaks;  // inicio/fim dos picos integrados (conferencia)
    QImage photo;
    bool wholePhoto = false;  // perfil cromatografico: inteiro, sem o recorte quadrado
};

struct GridOptions
{
    int channel = Chromatogram::kFidChannel;
    double start = 0.0, end = 60.0;
    int columns = 3;
    bool showPeaks = false;
    QString title;
};

// Sobreposicao (overlay) ou cascata de varios cromatogramas no mesmo eixo.
struct OverlayOptions
{
    enum Normalization { ToMaximum, Absolute };
    int channel = Chromatogram::kFidChannel;
    double start = 0.0, end = 60.0;
    Normalization normalization = ToMaximum;
    bool stacked = false;  // cascata: cada perfil deslocado verticalmente
    QString title;
};

// Grades das figuras do artigo (Figs. 3-4 e grades S2/S9-S11 do
// suplementar: um cromatograma por amostra, cada um normalizado ao maximo
// da janela, nome da amostra na cor do grupo) e grade de fotos (Fig. S1).
// Usado na tela e na exportacao (FigureExporter).
class ChromatogramGridRenderer
{
public:
    static void paintChromatograms(QPainter &painter, const QRectF &rect, const QVector<GridEntry> &entries,
        const GridOptions &options);
    static void paintPhotos(QPainter &painter, const QRectF &rect, const QVector<GridEntry> &entries, int columns,
        const QString &title);
    // Varios perfis no mesmo grafico, cada um numa cor, com legenda. Sem
    // normalizacao (Absolute) o eixo vertical e' o sinal do detector.
    static void paintOverlay(QPainter &painter, const QRectF &rect, const QVector<GridEntry> &entries,
        const OverlayOptions &options);
    static double overlayHeight(int count, bool stacked);
    // Cor do i-esimo perfil da sobreposicao (paleta de Okabe-Ito e extras).
    static QColor overlayColor(int index);
    // Altura sugerida da figura para n celulas (largura 900).
    static double suggestedHeight(int count, int columns, bool photos);
};

#endif // CHROMATOGRAMGRIDRENDERER_H
