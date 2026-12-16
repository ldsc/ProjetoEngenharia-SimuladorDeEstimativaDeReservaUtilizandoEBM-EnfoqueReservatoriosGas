#include "FigureExporter.h"

#include <QCoreApplication>
#include <QFileDialog>
#include <QImage>
#include <QPageSize>
#include <QPainter>
#include <QPdfWriter>
#include <QSettings>
#include <QSvgGenerator>

namespace {
constexpr double kPngScale = 300.0 / 96.0;
const QString kLastDirKey = QStringLiteral("export/lastFigureDir");
}

bool FigureExporter::exportToFile(const QString &path, const QSizeF &size, const PaintFunction &paint)
{
    const QString lower = path.toLower();
    if (lower.endsWith(QLatin1String(".svg"))) {
        QSvgGenerator svg;
        svg.setFileName(path);
        svg.setSize(size.toSize());
        svg.setViewBox(QRectF(QPointF(0, 0), size));
        svg.setTitle(QStringLiteral("GeoForense"));
        QPainter painter(&svg);
        paint(painter, QRectF(QPointF(0, 0), size));
        return painter.end();
    }
    if (lower.endsWith(QLatin1String(".pdf"))) {
        QPdfWriter pdf(path);
        pdf.setResolution(300);
        pdf.setPageSize(QPageSize(QSizeF(size.width() / 96.0 * 25.4, size.height() / 96.0 * 25.4), QPageSize::Millimeter));
        pdf.setPageMargins(QMarginsF(0, 0, 0, 0));
        QPainter painter(&pdf);
        const QRect page = painter.viewport();
        painter.scale(page.width() / size.width(), page.height() / size.height());
        paint(painter, QRectF(QPointF(0, 0), size));
        return painter.end();
    }
    QImage image((size * kPngScale).toSize(), QImage::Format_ARGB32);
    image.setDotsPerMeterX(static_cast<int>(300 / 0.0254));
    image.setDotsPerMeterY(static_cast<int>(300 / 0.0254));
    image.fill(Qt::white);
    QPainter painter(&image);
    painter.scale(kPngScale, kPngScale);
    paint(painter, QRectF(QPointF(0, 0), size));
    painter.end();
    return image.save(path);
}

QString FigureExporter::exportWithDialog(QWidget *parent, const QString &suggestedName, const QSizeF &size,
    const PaintFunction &paint)
{
    QSettings settings;
    const QString dir = settings.value(kLastDirKey, QDir::homePath()).toString();
    QString path = QFileDialog::getSaveFileName(parent,
        QCoreApplication::translate("FigureExporter", "Exportar figura"), QDir(dir).filePath(suggestedName + QStringLiteral(".png")),
        QCoreApplication::translate("FigureExporter", "PNG 300 dpi (*.png);;SVG editável (*.svg);;PDF (*.pdf)"));
    if (path.isEmpty())
        return {};
    if (!path.contains(QLatin1Char('.')))
        path += QStringLiteral(".png");
    settings.setValue(kLastDirKey, QFileInfo(path).absolutePath());
    return exportToFile(path, size, paint) ? path : QString();
}
