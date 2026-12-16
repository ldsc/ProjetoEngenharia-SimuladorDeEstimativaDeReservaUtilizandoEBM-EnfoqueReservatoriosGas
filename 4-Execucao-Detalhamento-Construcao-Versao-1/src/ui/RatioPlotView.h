#ifndef RATIOPLOTVIEW_H
#define RATIOPLOTVIEW_H

#include "FigureSpec.h"

#include <QWidget>

// Area de desenho da aba "Graficos": so guarda a figura e os dados e
// delega o desenho a FigureRenderer (o mesmo da exportacao).
class RatioPlotView : public QWidget
{
    Q_OBJECT

public:
    explicit RatioPlotView(QWidget *parent = nullptr);

    void setFigure(const FigureSpec &spec, const PlotData &data);
    void setMessage(const QString &message);
    const FigureSpec &spec() const { return m_spec; }
    const PlotData &data() const { return m_data; }

protected:
    void paintEvent(QPaintEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private:
    // Escala da figura (tamanho natural de FigureRenderer) na largura e
    // altura disponiveis: cabe inteira se der sem ficar abaixo de 1:1;
    // senao fica 1:1 (ou menor so pela largura) e a rolagem vertical do
    // QScrollArea em volta mostra o resto.
    double figureScale() const;
    void updateMinimumHeight();

    FigureSpec m_spec;
    PlotData m_data;
    QString m_message;
};

#endif // RATIOPLOTVIEW_H
