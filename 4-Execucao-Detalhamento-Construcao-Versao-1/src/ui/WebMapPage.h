#ifndef WEBMAPPAGE_H
#define WEBMAPPAGE_H

#include <QWebEnginePage>

// QWebEnginePage especializada so pra WebMapView: intercepta navegacoes
// pro esquema custom "bdlgqf://oilclicked/<id>" (disparado pelo
// JavaScript da pagina - ver WebMapView::htmlPage() - ao clicar num
// marcador) e devolve como sinal Qt, sem navegar de verdade. Evita puxar
// QWebChannel (mais uma dependencia) so pra essa ponte simples JS -> C++.
class WebMapPage : public QWebEnginePage
{
    Q_OBJECT

public:
    explicit WebMapPage(QObject *parent = nullptr);

signals:
    void oilClicked(int oilId);

protected:
    bool acceptNavigationRequest(const QUrl &url, NavigationType type, bool isMainFrame) override;
};

#endif // WEBMAPPAGE_H
