#ifndef DISTRIBUTIONCHARTVIEW_H
#define DISTRIBUTIONCHARTVIEW_H

#include <QChartView>
#include <QMap>
#include <QString>

// QChartView especializado - um QBarSeries de 1 QBarSet a partir de uma
// distribuicao no formato que StatisticsService::get*Distribution() ja
// devolve (QMap<QString,int>: valor -> contagem). Reusado pelas 3
// distribuicoes de StatisticsWidget (pais/tipo/status) - Fase 9.
//
// Encapsula aqui o ciclo de vida do QChart porque QChartView::setChart()
// nao deleta o QChart anterior sozinho (ver setDistribution()) - sem essa
// classe, cada refresh() de StatisticsWidget vazaria um QChart.
class DistributionChartView : public QChartView
{
    Q_OBJECT

public:
    explicit DistributionChartView(QWidget *parent = nullptr);

    // seriesTitle vira o titulo do grafico; distribution vazia (nenhuma
    // amostra com esse campo preenchido) gera um grafico sem barras, sem
    // erro - mesmo neutro do texto equivalente (StatisticsWidget::
    // formatDistribution). axisTitle vazio = "Amostras".
    void setDistribution(const QString &seriesTitle, const QMap<QString, int> &distribution,
        const QString &axisTitle = QString());
    // Escreve a contagem na ponta de cada barra (aba Estatisticas). Vale
    // a partir do proximo setDistribution().
    void setValueLabelsVisible(bool visible) { m_valueLabels = visible; }
    // Ordem pelo rotulo (crescente, de cima para baixo) em vez da
    // contagem - anos de analise no Dashboard.
    void setSortByLabel(bool byLabel) { m_sortByLabel = byLabel; }

private:
    bool m_valueLabels = false;
    bool m_sortByLabel = false;
};

#endif // DISTRIBUTIONCHARTVIEW_H
