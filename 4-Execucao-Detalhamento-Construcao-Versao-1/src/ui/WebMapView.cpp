#include "WebMapView.h"
#include "WebMapPage.h"
#include "Oil.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QUrl>
#include <QVBoxLayout>
#include <QWebEngineView>

namespace {
// Pagina auto-contida: Leaflet.js/CSS via CDN + tiles do OpenStreetMap -
// precisa de internet pra carregar de verdade (e o motivo de WebMapView
// ser so uma opcao online, nunca o padrao). Cores por tipo repetem
// ThemeManager::colorForOilType() (verde Natural / laranja Derramado) -
// nao da pra chamar C++ daqui, os valores ficam duplicados de proposito,
// com o mesmo comentario nos dois lugares se um mudar, mudar o outro.
//
// Clique num marcador dispara uma "navegacao" pra bdlgqf://oilclicked/N,
// interceptada por WebMapPage (nunca chega a navegar de verdade) - ponte
// simples JS -> C++ sem precisar de QWebChannel.
QString htmlPage()
{
    return QStringLiteral(R"HTML(<!DOCTYPE html>
<html>
<head>
<meta charset="utf-8"/>
<link rel="stylesheet" href="https://unpkg.com/leaflet@1.9.4/dist/leaflet.css"/>
<style>html,body,#map{height:100%;margin:0;padding:0;}</style>
</head>
<body>
<div id="map"></div>
<script src="https://unpkg.com/leaflet@1.9.4/dist/leaflet.js"></script>
<script>
var map = L.map('map').setView([0, 0], 2);
L.tileLayer('https://{s}.tile.openstreetmap.org/{z}/{x}/{y}.png', {
    attribution: '&copy; OpenStreetMap contributors',
    maxZoom: 19
}).addTo(map);

var markers = {};
var colors = { 'Óleo cru': '#34C759', 'Derramado': '#FF9500', 'Combustível': '#FF3B30', 'Rocha geradora': '#A2845E', 'Desemulsificante': '#AF52DE', 'Outro': '#8E8E93' };

function bdlgqfPlotOils(oils) {
    for (var id in markers) { map.removeLayer(markers[id]); }
    markers = {};
    oils.forEach(function (o) {
        var marker = L.circleMarker([o.latitude, o.longitude], {
            radius: 7, color: '#1D1D1F', weight: 1,
            fillColor: colors[o.type] || '#6E6E73', fillOpacity: 0.9
        }).addTo(map);
        marker.on('click', function () {
            window.location.href = 'bdlgqf://oilclicked/' + o.id;
        });
        markers[o.id] = marker;
    });
}

function bdlgqfHighlightOil(oilId) {
    for (var id in markers) {
        markers[id].setStyle({ weight: (Number(id) === oilId) ? 3 : 1 });
    }
}
</script>
</body>
</html>
)HTML");
}
}

WebMapView::WebMapView(QWidget *parent)
    : QWidget(parent)
    , m_view(new QWebEngineView(this))
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(m_view);

    auto *page = new WebMapPage(m_view);
    connect(page, &WebMapPage::oilClicked, this, &WebMapView::oilClicked);
    m_view->setPage(page);

    connect(m_view, &QWebEngineView::loadFinished, this, &WebMapView::onLoadFinished);
    // baseUrl https fake - evita bloqueio de conteudo misto ao buscar o
    // CDN/tiles (https) a partir de uma origem sem esquema https.
    m_view->setHtml(htmlPage(), QUrl(QStringLiteral("https://bdlgqf.local/")));
}

void WebMapView::plotOils(const QVector<std::shared_ptr<Oil>> &oils)
{
    m_pendingOils = oils;
    if (m_pageLoaded)
        runPlotScript();
}

void WebMapView::highlightOil(int oilId)
{
    if (!m_pageLoaded)
        return;
    m_view->page()->runJavaScript(QStringLiteral("bdlgqfHighlightOil(%1);").arg(oilId));
}

void WebMapView::onLoadFinished(bool ok)
{
    m_pageLoaded = ok;
    if (ok)
        runPlotScript();
}

void WebMapView::runPlotScript()
{
    // Mesma convencao "0.0/0.0 = nao preenchido" de StaticMapView::plotOils.
    QJsonArray array;
    for (const auto &oil : m_pendingOils) {
        if (!oil)
            continue;
        if (oil->latitude() == 0.0 && oil->longitude() == 0.0)
            continue;

        QJsonObject obj;
        obj.insert(QStringLiteral("id"), oil->id());
        obj.insert(QStringLiteral("latitude"), oil->latitude());
        obj.insert(QStringLiteral("longitude"), oil->longitude());
        obj.insert(QStringLiteral("type"), oil->type());
        array.append(obj);
    }

    const QString json = QString::fromUtf8(QJsonDocument(array).toJson(QJsonDocument::Compact));
    m_view->page()->runJavaScript(QStringLiteral("bdlgqfPlotOils(%1);").arg(json));
}
