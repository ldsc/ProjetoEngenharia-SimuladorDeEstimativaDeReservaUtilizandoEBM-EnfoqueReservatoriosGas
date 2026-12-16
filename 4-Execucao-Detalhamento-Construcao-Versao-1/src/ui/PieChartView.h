#ifndef PIECHARTVIEW_H
#define PIECHARTVIEW_H

#include <QChartView>
#include <QColor>
#include <QMap>
#include <QString>

#include <functional>

// QChartView especializado - um QPieSeries a partir de uma distribuicao no
// mesmo formato que StatisticsService::get*Distribution() ja devolve
// (QMap<QString,int>). Companheiro de DistributionChartView (barras) -
// usado quando o interesse e a proporcao do total, nao a contagem absoluta
// lado a lado (Dashboard, Fase 9).
//
// Mesmo cuidado de ciclo de vida de DistributionChartView - QChartView::
// setChart() nao deleta o QChart anterior sozinho, ver setDistribution().
//
// colorForLabel e opcional - quando informado, cada fatia usa essa cor em
// vez da paleta automatica do Qt Charts (ex.: Dashboard passa
// ThemeManager::colorForOilType() na pizza de tipo, pra bater com a cor ja
// usada nos badges de OilCardWidget e nos pontos do mapa).
class PieChartView : public QChartView
{
    Q_OBJECT

public:
    explicit PieChartView(QWidget *parent = nullptr);

    void setDistribution(const QString &seriesTitle, const QMap<QString, int> &distribution,
        const std::function<QColor(const QString &)> &colorForLabel = nullptr);
};

#endif // PIECHARTVIEW_H
