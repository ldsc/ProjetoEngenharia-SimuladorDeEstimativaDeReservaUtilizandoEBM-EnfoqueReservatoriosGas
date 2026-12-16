#ifndef MAPWIDGET_H
#define MAPWIDGET_H

#include <QWidget>

class OilService;
class MapView;
class QPushButton;
class QStackedWidget;

// Aba "Mapa": hospeda a implementacao ativa de MapView. StaticMapView
// (offline) sempre existe; WebMapView (online) so quando o projeto foi
// compilado com QtWebEngine disponivel (macro HAVE_WEBENGINE, definida
// no CMakeLists.txt so quando find_package(Qt6 COMPONENTS
// WebEngineWidgets) - sem REQUIRED - encontra o modulo). Sem QtWebEngine
// instalado, este widget funciona normalmente so com o mapa offline -
// nunca quebra o build nem a tela por causa disso (Planejamento.md,
// Fase 6).
//
// Selecao inicial: WebMapView se HAVE_WEBENGINE estiver definido E
// houver conectividade (QNetworkInformation::reachability(), quando
// disponivel); StaticMapView caso contrario. Botao no topo deixa o
// usuario forcar manualmente o offline mesmo com internet disponivel -
// so aparece quando as duas opcoes realmente existem.
class MapWidget : public QWidget
{
    Q_OBJECT

public:
    explicit MapWidget(OilService *oilService, QWidget *parent = nullptr);

public slots:
    // Recarrega os pontos plotados a partir de OilService::getAllOils() -
    // mesmo padrao de refresh() de OilLibraryWidget/StatisticsWidget.
    void refresh();

private slots:
    void onToggleClicked();
    void onOilClicked(int oilId);

private:
    void setupUi();

    // Cria WebMapView e adiciona ao QStackedWidget - so faz algo de
    // verdade quando compilado com HAVE_WEBENGINE (ver .cpp). Devolve se
    // a opcao online ficou disponivel, pra decidir se mostra o botao de
    // alternar.
    bool tryCreateWebMapView();

    // So retorna true de verdade quando HAVE_WEBENGINE esta definido -
    // sem QtWebEngine nao ha o que verificar, a resposta e sempre "usa
    // offline".
    bool hasNetworkConnectivity() const;

    void plotAllViews();
    void updateToggleButtonText();

    OilService *m_oilService;

    QStackedWidget *m_stack;
    QWidget *m_staticPage;
    QWidget *m_webPage; // nullptr se WebMapView nao foi compilado
    MapView *m_staticMapView;
    MapView *m_webMapView; // nullptr se WebMapView nao foi compilado
    bool m_usingWeb = false;

    QPushButton *m_toggleButton;
};

#endif // MAPWIDGET_H
