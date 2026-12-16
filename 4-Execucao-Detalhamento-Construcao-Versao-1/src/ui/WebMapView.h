#ifndef WEBMAPVIEW_H
#define WEBMAPVIEW_H

#include "MapView.h"

#include <QVector>
#include <QWidget>
#include <memory>

class Oil;
class QWebEngineView;

// Implementacao online (opcional) de MapView - QWebEngineView carregando
// uma pagina HTML com Leaflet.js + tiles do OpenStreetMap (via CDN/
// tileserver, precisa de internet - por isso e so uma opcao, nunca o
// padrao: ver StaticMapView e MapWidget). plotOils()/highlightOil()
// funcionam via JavaScript injetado (QWebEnginePage::runJavaScript()) -
// a pagina carrega uma vez so, os pontos sao atualizados chamando as
// funcoes JS bdlgqfPlotOils()/bdlgqfHighlightOil(), sem recarregar.
//
// So compilada quando HAVE_WEBENGINE esta definido (CMakeLists.txt:
// find_package(Qt6 COMPONENTS WebEngineWidgets) sem REQUIRED) -
// QtWebEngine e a dependencia mais pesada do projeto (Chromium
// embutido); sem ela instalada, o build usa so StaticMapView
// (Planejamento.md/convencoes do projeto - o offline nunca deixa de ser o padrao).
class WebMapView : public QWidget, public MapView
{
    Q_OBJECT

public:
    explicit WebMapView(QWidget *parent = nullptr);

    // Guarda os oleos e so manda pro JS quando a pagina ja tiver
    // carregado (ver onLoadFinished) - chamar antes disso e comum (a
    // pagina carrega de forma assincrona) e nao deve se perder.
    void plotOils(const QVector<std::shared_ptr<Oil>> &oils) override;

    void highlightOil(int oilId) override;

signals:
    // Emitido quando o usuario clica num marcador - ver WebMapPage
    // (intercepta a navegacao "bdlgqf://oilclicked/<id>" que o JS dispara).
    void oilClicked(int oilId);

private slots:
    void onLoadFinished(bool ok);

private:
    // htmlPage() e uma funcao livre no namespace anonimo do .cpp, nao um
    // metodo desta classe (nao usa nenhum estado da instancia).
    void runPlotScript();

    QWebEngineView *m_view;
    QVector<std::shared_ptr<Oil>> m_pendingOils;
    bool m_pageLoaded = false;
};

#endif // WEBMAPVIEW_H
