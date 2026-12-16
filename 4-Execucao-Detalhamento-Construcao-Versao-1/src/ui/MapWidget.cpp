#include "MapWidget.h"
#include "MapView.h"
#include "Oil.h"
#include "OilService.h"
#include "StaticMapView.h"
#include "ThemeManager.h"

#ifdef HAVE_WEBENGINE
#include "WebMapView.h"
#include <QNetworkInformation>
#endif

#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QStackedWidget>
#include <QVBoxLayout>

MapWidget::MapWidget(OilService *oilService, QWidget *parent)
    : QWidget(parent)
    , m_oilService(oilService)
    , m_stack(nullptr)
    , m_staticPage(nullptr)
    , m_webPage(nullptr)
    , m_staticMapView(nullptr)
    , m_webMapView(nullptr)
    , m_toggleButton(nullptr)
{
    setupUi();
    refresh();
}

void MapWidget::setupUi()
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(ThemeManager::spacingMD(), ThemeManager::spacingMD(),
        ThemeManager::spacingMD(), ThemeManager::spacingMD());
    layout->setSpacing(ThemeManager::spacing());

    auto *title = new QLabel(tr("Mapa de Origem das Amostras"), this);
    title->setStyleSheet(QStringLiteral("font-size: 18px; font-weight: 600;"));

    // Sem botao "Atualizar" - ver racional em OilLibraryWidget::setupUi().
    m_toggleButton = new QPushButton(this);
    connect(m_toggleButton, &QPushButton::clicked, this, &MapWidget::onToggleClicked);

    auto *toolbar = new QHBoxLayout();
    toolbar->addWidget(title);
    toolbar->addStretch();
    toolbar->addWidget(m_toggleButton);
    layout->addLayout(toolbar);

    m_stack = new QStackedWidget(this);

    auto *staticView = new StaticMapView(m_stack);
    m_staticMapView = staticView;
    connect(staticView, &StaticMapView::oilClicked, this, &MapWidget::onOilClicked);
    m_staticPage = staticView;
    m_stack->addWidget(m_staticPage);

    layout->addWidget(m_stack);

    // So cria de verdade se compilado com HAVE_WEBENGINE (ver
    // tryCreateWebMapView()) - QtWebEngine e opcional, o botao de
    // alternar so aparece quando as duas opcoes existem.
    const bool webAvailable = tryCreateWebMapView();
    m_usingWeb = webAvailable && hasNetworkConnectivity();

    m_toggleButton->setVisible(webAvailable);
    m_stack->setCurrentWidget(m_usingWeb ? m_webPage : m_staticPage);
    updateToggleButtonText();
}

bool MapWidget::tryCreateWebMapView()
{
#ifdef HAVE_WEBENGINE
    auto *webView = new WebMapView(m_stack);
    m_webMapView = webView;
    connect(webView, &WebMapView::oilClicked, this, &MapWidget::onOilClicked);
    m_webPage = webView;
    m_stack->addWidget(m_webPage);
    return true;
#else
    return false;
#endif
}

bool MapWidget::hasNetworkConnectivity() const
{
#ifdef HAVE_WEBENGINE
    // loadDefaultBackend() carrega o plugin de reachability da
    // plataforma - pode nao existir em toda configuracao/SO; sem ele,
    // assume offline por seguranca (StaticMapView sempre funciona,
    // WebMapView exige conectividade real pra valer a pena).
    if (QNetworkInformation::loadDefaultBackend() && QNetworkInformation::instance()) {
        const auto reachability = QNetworkInformation::instance()->reachability();
        return reachability == QNetworkInformation::Reachability::Local
            || reachability == QNetworkInformation::Reachability::Site
            || reachability == QNetworkInformation::Reachability::Online;
    }
    return false;
#else
    return false;
#endif
}

void MapWidget::onToggleClicked()
{
    m_usingWeb = !m_usingWeb;
    m_stack->setCurrentWidget(m_usingWeb ? m_webPage : m_staticPage);
    updateToggleButtonText();
}

void MapWidget::updateToggleButtonText()
{
    m_toggleButton->setText(m_usingWeb ? tr("Usar mapa offline") : tr("Usar mapa online"));
}

void MapWidget::onOilClicked(int oilId)
{
    // Sem ficha de amostra ainda - so realca o ponto clicado nos dois
    // mapas (quando existirem), pra quando essa tela existir so conectar
    // aqui tambem.
    if (m_staticMapView)
        m_staticMapView->highlightOil(oilId);
    if (m_webMapView)
        m_webMapView->highlightOil(oilId);
}

void MapWidget::refresh()
{
    plotAllViews();
}

void MapWidget::plotAllViews()
{
    const QVector<std::shared_ptr<Oil>> oils = m_oilService->getAllOils();
    if (m_staticMapView)
        m_staticMapView->plotOils(oils);
    if (m_webMapView)
        m_webMapView->plotOils(oils);
}
