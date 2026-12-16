#ifndef PCASCATTERCHARTVIEW_H
#define PCASCATTERCHARTVIEW_H

#include <QChartView>
#include <QMap>
#include <QString>
#include <QVector>

// Grafico de dispersao (PC1 x PC2) do resultado de PcaService::computePca()
// - aba "Analise Multivariada" (Fase 10). Mesmo padrao das outras
// *ChartView do projeto (DistributionChartView/PieChartView/
// CorrelationRadarChartView): so visualiza, nao calcula nada de dominio,
// e encapsula o ciclo de vida do QChart (QChartView::setChart() nao
// deleta o QChart anterior sozinho).
//
// Uma QScatterSeries por valor distinto de colorGroup (normalmente
// Oil::type() - "Natural"/"Derramado") - assim a legenda mostra um item
// por tipo, nao um por amostra, e cada serie usa a cor de
// ThemeManager::colorForOilType() (mesma cor ja usada no mapa/badges de
// OilCardWidget). Nome da amostra aparece como tooltip ao passar o mouse
// (QToolTip, via QXYSeries::hovered) - com 31 amostras reais, rotulo
// direto no ponto ficaria ilegivel (Planejamento.md, Fase 10).
class PcaScatterChartView : public QChartView
{
    Q_OBJECT

public:
    struct Point {
        QString name;
        QString colorGroup;
        double pc1;
        double pc2;
    };

    explicit PcaScatterChartView(QWidget *parent = nullptr);

    // pc1AxisTitle/pc2AxisTitle ja vem formatados com a variancia
    // explicada (ex.: "PC1 (42.3%)") - quem monta o texto e' o widget,
    // esta classe so exibe.
    void setPoints(const QVector<Point> &points, const QString &pc1AxisTitle,
        const QString &pc2AxisTitle);

    // Grafico vazio com uma mensagem central - estado inicial, antes do
    // primeiro "Calcular PCA" (ou quando a selecao atual nao permite
    // calcular - ver MultivariateAnalysisWidget).
    void clearChart(const QString &message = QString());

private:
    // series->points() guarda os mesmos QPointF passados em append() -
    // indexOf() localiza qual ponto foi hovered (hovered() so devolve a
    // coordenada, nao um indice) pra recuperar o nome correspondente.
    QMap<QObject *, QVector<QString>> m_namesBySeries;
};

#endif // PCASCATTERCHARTVIEW_H
