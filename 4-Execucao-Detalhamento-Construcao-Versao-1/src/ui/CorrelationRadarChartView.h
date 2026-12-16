#ifndef CORRELATIONRADARCHARTVIEW_H
#define CORRELATIONRADARCHARTVIEW_H

#include <QChartView>
#include <QMap>
#include <QString>
#include <QVector>

// Radar (QPolarChart) do CorrelationDialog (Fase 10) - um eixo por
// biomarcador escolhido, uma serie sobreposta por amostra exibida (base +
// candidatas). Mesmo padrao de DistributionChartView: encapsula o ciclo de
// vida do QChart (QChartView::setChart() nao deleta o anterior sozinho).
//
// So visualiza - nao calcula nada de dominio (isso e CorrelationService).
// Desacoplado de CorrelationResult/Oil de proposito (so QString/double) -
// quem monta a lista de Series e o CorrelationDialog.
class CorrelationRadarChartView : public QChartView
{
    Q_OBJECT

public:
    // Uma amostra exibida no radar - name vira o rotulo na legenda,
    // values so tem entrada pros biomarcadores calculaveis nesta amostra
    // (biomarcador ausente = nao aparece no mapa, nao vira 0 - ver
    // setResults()).
    struct Series {
        QString name;
        QMap<QString, double> values;
    };

    explicit CorrelationRadarChartView(QWidget *parent = nullptr);

    // biomarkers define os eixos, na ordem dada (primeiro selecionado =
    // topo do radar, sentido horario). series[0] e sempre a amostra base
    // (convencao do CorrelationDialog, nao verificada aqui).
    //
    // Normalizacao min-max POR EIXO (nao global): pra cada biomarcador,
    // olha o valor bruto em todas as series que o tem e escala pro maior
    // virar 100% e o menor 0% - razoes com escalas bem diferentes entre
    // si (uma ~0.8, outra ~50) senao ficariam incomparaveis no mesmo
    // raio. Eixo com um unico valor presente (ou todos iguais) vira 50%
    // pra todas as series - nao ha "maior/menor" real ali, e 50% nao
    // favorece nenhuma leitura (nem "no maximo", nem "no minimo").
    //
    // Biomarcador ausente numa serie (nao esta no values dela) interrompe
    // a linha naquele eixo em vez de plotar 0% - um 0% enganaria
    // insinuando um valor real baixo. Ver comentario em setResults().
    void setResults(const QVector<QString> &biomarkers, const QVector<Series> &series);

    // Radar vazio com uma mensagem central - estado inicial do dialogo,
    // antes do primeiro "Buscar correlações".
    void clearChart();

private:
    // Passe 1: acha min/max por eixo entre so as series que tem aquele
    // biomarcador. Passe 2: normaliza; retorna, por serie, os pontos
    // presentes na forma (indice do eixo -> percentual 0-100).
    static QVector<QMap<int, double>> normalizePerAxis(
        const QVector<QString> &biomarkers, const QVector<Series> &series);
};

#endif // CORRELATIONRADARCHARTVIEW_H
