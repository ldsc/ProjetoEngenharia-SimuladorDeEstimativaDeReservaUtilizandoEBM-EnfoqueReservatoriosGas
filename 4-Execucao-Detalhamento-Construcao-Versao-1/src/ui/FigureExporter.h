#ifndef FIGUREEXPORTER_H
#define FIGUREEXPORTER_H

#include <QSizeF>
#include <QString>
#include <functional>

class QPainter;
class QRectF;
class QWidget;

// Exporta qualquer figura desenhada por QPainter (graficos, grade de
// cromatogramas, grade de fotos) em PNG (300 dpi), SVG (editavel no
// Inkscape, como as figuras do artigo) ou PDF - o formato sai da extensao
// escolhida no dialogo. size: tamanho logico em pixels a 96 dpi.
class FigureExporter
{
public:
    using PaintFunction = std::function<void(QPainter &, const QRectF &)>;

    // Abre o dialogo de salvar; devolve o caminho gravado ou vazio.
    static QString exportWithDialog(QWidget *parent, const QString &suggestedName, const QSizeF &size,
        const PaintFunction &paint);
    // Sem dialogo (tambem usado em teste).
    static bool exportToFile(const QString &path, const QSizeF &size, const PaintFunction &paint);
};

#endif // FIGUREEXPORTER_H
