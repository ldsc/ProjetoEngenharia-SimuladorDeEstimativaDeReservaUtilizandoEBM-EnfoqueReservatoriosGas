#include "StaticMapView.h"

#include "Oil.h"
#include "ThemeManager.h"

#include <QMouseEvent>
#include <QPainter>
#include <QPaintEvent>
#include <QPainterPath>
#include <cmath>

namespace {
// Raio do ponto desenhado e margem extra de tolerancia pro clique -
// maior que o raio visual, pra nao exigir precisao de pixel do usuario.
constexpr double kPointRadius = 5.0;
constexpr double kClickTolerance = 4.0;
}

StaticMapView::StaticMapView(QWidget *parent)
    : QWidget(parent)
{
    setMinimumSize(480, 240);
}

void StaticMapView::plotOils(const QVector<std::shared_ptr<Oil>> &oils)
{
    m_plottedOils.clear();
    for (const auto &oil : oils) {
        if (!oil)
            continue;
        // Convencao "0.0/0.0 = nao preenchido" - ver racional no header.
        if (oil->latitude() == 0.0 && oil->longitude() == 0.0)
            continue;
        m_plottedOils.append({oil->id(), oil->latitude(), oil->longitude(), oil->type()});
    }
    update();
}

void StaticMapView::highlightOil(int oilId)
{
    m_highlightedOilId = oilId;
    update();
}

QPointF StaticMapView::projectToWidget(double latitude, double longitude) const
{
    // Projecao equiretangular: longitude/latitude mapeadas linearmente
    // pro retangulo do widget.
    const double x = (longitude + 180.0) / 360.0 * width();
    const double y = (90.0 - latitude) / 180.0 * height();
    return QPointF(x, y);
}

void StaticMapView::drawContinents(QPainter &painter) const
{
    painter.save();
    painter.setPen(QPen(ThemeManager::border(), 1));
    painter.setBrush(ThemeManager::background());

    // Cada anel pode cruzar o antimeridiano (longitude pulando de perto
    // de +180 pra perto de -180, ex.: Antartida/Asia oriental) - a
    // projecao equiretangular simples nao "enrola" isso sozinha, entao
    // um segmento que cruza viraria uma linha horizontal falsa cortando
    // o mapa inteiro. Deteccao: salto de longitude bruto (nao
    // projetado) maior que 180 graus entre dois pontos consecutivos do
    // mesmo anel quebra o traco ali (moveTo em vez de lineTo) em vez de
    // conectar.
    for (const QVector<QPointF> &ring : continentOutlines()) {
        QPainterPath path;
        bool started = false;
        double previousLon = 0.0;
        for (const QPointF &lonLat : ring) {
            const double lon = lonLat.x();
            const double lat = lonLat.y();
            const QPointF projected = projectToWidget(lat, lon);
            if (!started || std::abs(lon - previousLon) > 180.0) {
                path.moveTo(projected);
                started = true;
            } else {
                path.lineTo(projected);
            }
            previousLon = lon;
        }
        painter.drawPath(path);
    }

    painter.restore();
}

void StaticMapView::drawGraticule(QPainter &painter) const
{
    painter.save();

    // Linhas de grade leves (fino + cor clara com transparencia extra) -
    // antes usavam a cor de borda solida, pesadas demais cortando o mapa
    // inteiro (Bloco 7, Planejamento.md - "reduza o peso visual"); com o
    // contorno de continente novo abaixo, a grade so precisa dar
    // referencia de coordenada, nao competir visualmente com o desenho.
    QColor gridColor = ThemeManager::border();
    gridColor.setAlpha(110);
    painter.setPen(QPen(gridColor, 1));
    for (int lon = -180; lon <= 180; lon += 30) {
        const double x = projectToWidget(0.0, lon).x();
        painter.drawLine(QPointF(x, 0.0), QPointF(x, height()));
    }
    for (int lat = -90; lat <= 90; lat += 30) {
        const double y = projectToWidget(lat, 0.0).y();
        painter.drawLine(QPointF(0.0, y), QPointF(width(), y));
    }

    painter.setPen(QPen(ThemeManager::textSecondary()));
    for (int lon = -180; lon <= 180; lon += 30) {
        const double x = projectToWidget(0.0, lon).x();
        painter.drawText(QPointF(x + 2.0, 12.0), QString::number(lon));
    }
    for (int lat = -90; lat <= 90; lat += 30) {
        const double y = projectToWidget(lat, 0.0).y();
        painter.drawText(QPointF(2.0, y - 2.0), QString::number(lat));
    }

    painter.restore();
}

void StaticMapView::drawOils(QPainter &painter) const
{
    painter.save();
    for (const auto &plotted : m_plottedOils) {
        const QPointF center = projectToWidget(plotted.latitude, plotted.longitude);

        if (plotted.oilId == m_highlightedOilId)
            painter.setPen(QPen(ThemeManager::textPrimary(), 2));
        else
            painter.setPen(Qt::NoPen);

        painter.setBrush(ThemeManager::colorForOilType(plotted.type));
        painter.drawEllipse(center, kPointRadius, kPointRadius);
    }
    painter.restore();
}

void StaticMapView::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.fillRect(rect(), ThemeManager::surface());
    drawContinents(painter);
    drawGraticule(painter);
    drawOils(painter);
}

void StaticMapView::mousePressEvent(QMouseEvent *event)
{
    if (event->button() != Qt::LeftButton) {
        QWidget::mousePressEvent(event);
        return;
    }

    const QPointF clickPos = event->position();
    for (const auto &plotted : m_plottedOils) {
        const QPointF center = projectToWidget(plotted.latitude, plotted.longitude);
        const double dx = clickPos.x() - center.x();
        const double dy = clickPos.y() - center.y();
        if (std::sqrt(dx * dx + dy * dy) <= kPointRadius + kClickTolerance) {
            emit oilClicked(plotted.oilId);
            return;
        }
    }
    QWidget::mousePressEvent(event);
}

// Contornos de continentes muito simplificados (Bloco 7,
// Planejamento.md - "Sistema de tokens"/"nivelar mapa offline") -
// derivado do dataset publico Natural Earth 110m Land
// (naturalearthdata.com, dominio publico), reduzido via Douglas-
// Peucker (epsilon ~1.5 grau) e filtrado pras maiores massas de
// terra (area aproximada acima de um limiar em graus^2) - so o
// suficiente pra dar contexto visual de posicao, no espirito do
// pedido ("nao precisa ser detalhado"). Antartida excluida de
// proposito (sem relevancia pra origem de amostra de oleo + anel
// circumpolar que atravessa o antimeridiano varias vezes, quebraria
// a heuristica de moveTo/lineTo em drawContinents()). Cada sub-array
// e um anel fechado de pontos (longitude, latitude), em graus.
const QVector<QVector<QPointF>> &StaticMapView::continentOutlines()
{
    static const QVector<QVector<QPointF>> kOutlines = {
        {{107.0, 77.0}, {114.1, 75.8}, {109.4, 74.2}, {127.0, 73.6}, {131.3, 70.8}, {140.5, 72.8}, {169.6, 68.7}, {175.7, 69.9}, {180.0, 69.0}, {180.0, 65.0}, {177.4, 64.6}, {179.2, 62.3}, {163.5, 59.9}, {162.1, 54.9}, {156.8, 51.0}, {155.9, 56.8}, {164.5, 62.6}, {156.7, 61.4}, {155.0, 59.1}, {142.2, 59.0}, {135.1, 54.7}, {141.4, 52.2}, {138.2, 46.3}, {127.5, 39.8}, {129.1, 35.1}, {126.5, 34.4}, {125.3, 39.6}, {121.1, 38.9}, {121.6, 40.9}, {118.0, 39.2}, {122.4, 37.5}, {119.2, 34.9}, {121.7, 28.2}, {115.9, 22.8}, {105.9, 19.8}, {109.3, 13.4}, {105.2, 8.6}, {100.1, 13.4}, {99.2, 9.2}, {104.2, 1.3}, {98.3, 7.8}, {97.2, 16.9}, {94.2, 16.0}, {91.4, 22.8}, {80.3, 15.9}, {77.5, 8.0}, {72.6, 21.4}, {70.5, 20.9}, {66.4, 25.4}, {57.4, 25.7}, {48.0, 30.0}, {51.8, 24.0}, {56.4, 26.4}, {59.8, 22.3}, {55.3, 17.2}, {43.5, 12.6}, {34.9, 29.5}, {33.9, 27.6}, {32.4, 29.9}, {42.7, 11.7}, {51.0, 10.6}, {39.2, -4.7}, {40.8, -14.7}, {34.8, -19.8}, {35.6, -23.7}, {32.2, -28.8}, {25.8, -33.9}, {18.4, -34.1}, {11.8, -18.1}, {13.7, -10.7}, {8.8, -1.1}, {9.4, 3.7}, {4.3, 6.3}, {-9.0, 4.8}, {-16.6, 12.2}, {-17.0, 21.9}, {-5.9, 35.8}, {9.5, 37.4}, {10.3, 33.8}, {19.1, 30.3}, {21.5, 32.8}, {33.8, 31.0}, {36.2, 36.7}, {27.6, 36.7}, {26.2, 39.5}, {41.7, 42.0}, {36.7, 45.2}, {39.1, 47.3}, {33.9, 44.4}, {30.7, 46.6}, {27.7, 42.6}, {28.8, 41.1}, {22.6, 40.3}, {24.0, 37.7}, {22.5, 36.4}, {19.5, 41.7}, {13.1, 45.7}, {12.6, 44.1}, {18.5, 40.2}, {16.1, 38.0}, {8.9, 44.4}, {3.1, 43.1}, {-2.1, 36.7}, {-8.9, 36.9}, {-9.4, 43.0}, {-1.4, 44.0}, {-4.6, 48.7}, {8.1, 53.5}, {8.5, 57.1}, {10.6, 57.7}, {10.9, 54.0}, {19.7, 54.4}, {21.6, 57.4}, {24.1, 57.0}, {23.3, 59.2}, {29.1, 60.0}, {21.3, 60.7}, {21.5, 63.2}, {25.4, 65.1}, {22.2, 65.7}, {17.8, 62.7}, {18.8, 60.1}, {15.9, 56.1}, {12.9, 55.4}, {10.4, 59.5}, {5.7, 58.6}, {5.0, 62.0}, {24.5, 71.0}, {41.1, 67.5}, {33.2, 66.6}, {37.0, 63.8}, {43.9, 66.1}, {43.5, 68.6}, {46.3, 66.7}, {60.6, 69.9}, {68.5, 68.1}, {66.7, 71.0}, {72.6, 72.8}, {72.4, 66.2}, {75.1, 67.8}, {73.1, 71.4}, {74.7, 72.8}, {81.5, 71.8}, {80.5, 73.6}, {87.2, 75.1}, {107.0, 77.0}},
        {{-90.5, 69.5}, {-87.4, 67.2}, {-85.5, 69.9}, {-82.6, 69.7}, {-81.3, 67.6}, {-93.2, 62.0}, {-94.7, 58.9}, {-92.3, 57.1}, {-82.3, 55.1}, {-79.9, 51.2}, {-79.8, 54.7}, {-76.5, 56.5}, {-78.1, 62.3}, {-73.8, 62.4}, {-67.6, 58.2}, {-64.6, 60.3}, {-55.7, 52.1}, {-66.4, 50.2}, {-71.1, 46.8}, {-65.1, 49.2}, {-64.5, 46.2}, {-59.8, 45.9}, {-65.4, 43.5}, {-64.4, 45.3}, {-67.1, 45.1}, {-75.9, 37.2}, {-76.3, 39.2}, {-75.7, 35.6}, {-81.3, 31.4}, {-80.4, 25.2}, {-84.1, 30.1}, {-96.6, 28.3}, {-96.3, 19.3}, {-92.0, 18.7}, {-87.1, 21.5}, {-88.9, 15.9}, {-83.4, 15.3}, {-83.8, 11.1}, {-81.4, 8.8}, {-76.8, 8.6}, {-71.8, 12.4}, {-71.7, 9.1}, {-69.9, 12.2}, {-61.9, 10.7}, {-57.1, 6.0}, {-51.3, 4.2}, {-50.4, -0.1}, {-40.0, -2.9}, {-34.7, -7.3}, {-40.9, -21.9}, {-47.6, -24.9}, {-53.8, -34.4}, {-58.4, -33.9}, {-56.8, -36.9}, {-65.1, -41.1}, {-63.5, -42.6}, {-67.3, -45.6}, {-66.0, -48.1}, {-71.0, -53.8}, {-74.9, -52.3}, {-75.6, -46.6}, {-72.7, -42.4}, {-74.3, -43.2}, {-70.2, -19.8}, {-81.2, -6.1}, {-80.9, -1.1}, {-77.1, 3.8}, {-78.2, 8.3}, {-80.9, 7.2}, {-87.5, 13.3}, {-103.5, 18.3}, {-114.8, 31.8}, {-109.4, 23.2}, {-112.2, 24.7}, {-124.4, 40.3}, {-124.7, 48.2}, {-122.6, 47.1}, {-122.8, 49.0}, {-134.1, 58.1}, {-147.1, 60.9}, {-151.7, 59.2}, {-150.6, 61.3}, {-164.8, 54.4}, {-157.0, 58.9}, {-162.0, 58.7}, {-166.1, 61.5}, {-160.8, 64.8}, {-168.1, 65.7}, {-161.7, 66.1}, {-166.8, 68.4}, {-156.6, 71.4}, {-108.9, 67.4}, {-96.1, 67.3}, {-94.2, 69.1}, {-96.5, 70.1}, {-95.2, 71.9}, {-90.5, 69.5}},
        {{143.6, -13.8}, {153.1, -26.1}, {150.0, -37.4}, {140.6, -38.0}, {138.2, -34.4}, {136.8, -35.3}, {137.8, -32.9}, {136.0, -34.9}, {131.3, -31.5}, {115.0, -34.2}, {114.1, -21.8}, {120.9, -19.7}, {125.7, -14.2}, {129.6, -15.0}, {132.4, -11.1}, {136.5, -11.9}, {135.5, -15.0}, {140.2, -17.7}, {142.5, -10.7}, {143.6, -13.8}},
        {{-27.1, 83.5}, {-20.8, 82.7}, {-31.9, 82.2}, {-12.2, 81.3}, {-20.0, 80.2}, {-17.7, 80.1}, {-19.7, 78.8}, {-18.5, 77.0}, {-21.7, 76.6}, {-19.4, 74.3}, {-24.8, 72.3}, {-21.8, 70.7}, {-26.4, 70.2}, {-22.3, 70.1}, {-39.8, 65.5}, {-43.4, 60.1}, {-51.6, 63.6}, {-54.0, 67.2}, {-50.9, 69.9}, {-54.7, 69.6}, {-51.4, 70.6}, {-55.8, 71.7}, {-58.6, 75.5}, {-73.3, 78.0}, {-62.7, 81.8}, {-27.1, 83.5}},
        {{-86.6, 73.2}, {-72.2, 71.6}, {-61.9, 66.9}, {-63.9, 65.0}, {-68.0, 66.3}, {-64.7, 63.4}, {-68.8, 63.7}, {-66.2, 61.9}, {-77.7, 64.2}, {-72.9, 67.7}, {-89.9, 71.2}, {-86.6, 73.2}},
        {{-68.5, 83.1}, {-61.9, 82.6}, {-76.9, 79.3}, {-75.4, 78.5}, {-80.6, 76.2}, {-89.5, 76.5}, {-85.0, 77.5}, {-88.0, 78.4}, {-85.1, 79.3}, {-86.9, 80.3}, {-81.8, 80.5}, {-91.6, 81.9}, {-68.5, 83.1}},
        {{134.1, -1.2}, {135.5, -3.4}, {138.3, -1.7}, {144.6, -3.9}, {150.7, -10.6}, {144.7, -7.6}, {137.6, -8.4}, {137.9, -5.4}, {130.5, -0.9}, {134.1, -1.2}},
        {{117.9, 1.8}, {116.1, -4.0}, {110.2, -2.9}, {109.1, -0.5}, {116.7, 6.9}, {119.2, 5.4}, {117.9, 1.8}},
        {{-114.2, 73.1}, {-106.5, 73.1}, {-101.1, 69.6}, {-113.3, 68.5}, {-117.3, 70.0}, {-112.4, 70.4}, {-119.4, 71.6}, {-114.2, 73.1}},
        {{50.1, -13.6}, {47.1, -24.9}, {44.0, -25.0}, {44.4, -16.2}, {49.2, -12.0}, {50.1, -13.6}},
    };
    return kOutlines;
}
