#include "RatioPlotView.h"

#include "FigureRenderer.h"

#include <QPainter>

#include <algorithm>

RatioPlotView::RatioPlotView(QWidget *parent)
    : QWidget(parent)
{
    setMinimumSize(480, 360);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
}

void RatioPlotView::setFigure(const FigureSpec &spec, const PlotData &data)
{
    m_spec = spec;
    m_data = data;
    m_message.clear();
    updateMinimumHeight();
    update();
}

void RatioPlotView::setMessage(const QString &message)
{
    m_message = message;
    updateMinimumHeight();
    update();
}

double RatioPlotView::figureScale() const
{
    // Area visivel: viewport do QScrollArea quando houver (o proprio
    // widget cresce com setMinimumHeight, nao serve de referencia).
    const QWidget *viewport = parentWidget();
    const QSize avail = viewport ? viewport->size() : size();
    const QSizeF natural = FigureRenderer::naturalSize(m_spec, m_data);
    const double fitW = avail.width() / natural.width();
    const double fitH = avail.height() / natural.height();
    const double fit = std::min(fitW, fitH);
    return fit >= 1.0 ? fit : std::min(fitW, 1.0);
}

void RatioPlotView::updateMinimumHeight()
{
    if (!m_message.isEmpty() || m_spec.panels.isEmpty()) {
        setMinimumHeight(360);
        return;
    }
    setMinimumHeight(static_cast<int>(FigureRenderer::naturalSize(m_spec, m_data).height() * figureScale()));
}

void RatioPlotView::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    updateMinimumHeight();
}

void RatioPlotView::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.fillRect(rect(), Qt::white);
    if (!m_message.isEmpty() || m_spec.panels.isEmpty()) {
        painter.setPen(QColor(110, 110, 110));
        painter.drawText(rect().adjusted(20, 20, -20, -20), Qt::AlignCenter | Qt::TextWordWrap, m_message);
        return;
    }
    const QSizeF natural = FigureRenderer::naturalSize(m_spec, m_data);
    const double scale = figureScale();
    painter.translate(std::max(0.0, (width() - natural.width() * scale) / 2), 0);
    painter.scale(scale, scale);
    FigureRenderer::paint(painter, QRectF(QPointF(0, 0), natural), m_spec, m_data);
}
