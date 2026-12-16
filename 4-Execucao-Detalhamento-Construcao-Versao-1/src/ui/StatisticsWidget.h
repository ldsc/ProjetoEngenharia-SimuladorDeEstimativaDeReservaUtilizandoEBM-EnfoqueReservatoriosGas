#ifndef STATISTICSWIDGET_H
#define STATISTICSWIDGET_H

#include <QVector>
#include <QHash>
#include <QWidget>

class DistributionChartView;
class OilService;
class StatisticsService;
class QLabel;

// Aba "Estatisticas": recalcula StatisticsData/distribuicoes via
// StatisticsService sobre OilService::getAllOils() e mostra grau API,
// profundidade e distribuicoes por pais/tipo/status.
//
// Grau API e profundidade em numeros grandes (cartoes); distribuicoes
// por pais/tipo/status em DistributionChartView com o valor em cada barra
// (a lista em texto que ficava ao lado foi retirada em out/2026 - repetia
// os mesmos numeros). Sem histograma pra grau
// API/profundidade ainda - exigiria decidir faixas/bins, complexidade a
// mais que pode ficar pra depois (Planejamento.md, Fase 9).
//
// Sem diagrama formal - uml/classes.puml so cobre dominio/persistencia/
// negocio, nao a camada de interface.
class StatisticsWidget : public QWidget
{
    Q_OBJECT

public:
    explicit StatisticsWidget(OilService *oilService, StatisticsService *statisticsService,
        QWidget *parent = nullptr);

public slots:
    // Recarrega o cache do OilService e recalcula tudo - chamado por
    // MainWindow::refreshAllTabs(), ver OilLibraryWidget::setupUi() (sem
    // botao "Atualizar" proprio, redundante desde OilService::oilsChanged()).
    void refresh();

private:
    void setupUi();
    void updateDisplay();

    OilService *m_oilService;
    StatisticsService *m_statisticsService;

    // Media, desvio, minimo, maximo e numero de amostras, nessa ordem.
    QVector<QLabel *> m_apiValues;
    QVector<QLabel *> m_depthValues;

    DistributionChartView *m_countryChart;
    DistributionChartView *m_typeChart;
    DistributionChartView *m_statusChart;
    QHash<DistributionChartView *, QLabel *> m_notes;  // "N sem valor (fora do gráfico)" sob cada gráfico
};

#endif // STATISTICSWIDGET_H
