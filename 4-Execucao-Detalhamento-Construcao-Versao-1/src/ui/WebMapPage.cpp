#include "WebMapPage.h"

#include <QUrl>

WebMapPage::WebMapPage(QObject *parent)
    : QWebEnginePage(parent)
{
}

bool WebMapPage::acceptNavigationRequest(const QUrl &url, QWebEnginePage::NavigationType type, bool isMainFrame)
{
    Q_UNUSED(type);
    Q_UNUSED(isMainFrame);

    if (url.scheme() != QLatin1String("bdlgqf"))
        return true;

    // bdlgqf://oilclicked/<id> - host vem sempre em minusculo (QUrl
    // normaliza), por isso o JS usa "oilclicked" (ver WebMapView).
    if (url.host() == QLatin1String("oilclicked")) {
        const QString idText = url.path().mid(1); // remove a barra inicial
        bool ok = false;
        const int oilId = idText.toInt(&ok);
        if (ok)
            emit oilClicked(oilId);
    }

    return false; // nunca navega de verdade - so usa a URL como sinal
}
