#ifndef DENDROGRAMVIEW_H
#define DENDROGRAMVIEW_H

#include <QString>
#include <QVector>
#include <QWidget>

// Desenho customizado (QPainter puro - dendrograma não é um tipo de
// gráfico suportado pelo Qt Charts) da árvore de fusão de
// HierarchicalClusterService::computeClusters() - sub-aba "Dendrograma"
// da aba "Análise Multivariada" (Fase 10). Só visualiza - não calcula
// nada de domínio, mesmo padrão das outras *ChartView (PcaScatterChartView/
// CorrelationRadarChartView/etc.), só que aqui não há equivalente pronto
// no Qt Charts.
//
// Desacoplado de HierarchicalClusterResult de propósito (só QString/int/
// double) - mesma ideia de CorrelationRadarChartView::Series.
//
// Largura horizontal fixa por folha (kLeafSpacing px) - a largura total
// (sizeHint()) cresce com o número de amostras, pensada pra morar dentro
// de um QScrollArea com scroll horizontal em vez de espremer nomes
// longos com muitas amostras (mesmo cuidado já tomado antes com a
// "coluna cortada" do CorrelationDialog - Planejamento.md, Fase 10).
class DendrogramView : public QWidget
{
    Q_OBJECT

public:
    // Um passo de fusão, mesma forma de ClusterMerge.
    struct Merge {
        int left = -1;
        int right = -1;
        double height = 0.0;
    };

    explicit DendrogramView(QWidget *parent = nullptr);

    // leafNames: rótulo de cada folha (0..n-1), na mesma ordem dos
    // índices usados em merges (mesmo padrão de
    // HierarchicalClusterResult::oilIds/merges). merges: n-1 fusões, em
    // ordem crescente de altura. leafClusterLabel: rótulo de cluster
    // (1..k) de cada folha, mesma ordem de leafNames - de
    // HierarchicalClusterService::cutTree(); usado pra colorir os ramos
    // abaixo do corte (ramo acima do corte, onde clusters diferentes se
    // juntam, fica numa cor neutra). cutHeight: altura onde a linha
    // pontilhada de corte é desenhada.
    void setDendrogram(const QVector<QString> &leafNames, const QVector<Merge> &merges,
        const QVector<int> &leafClusterLabel, double cutHeight);

    // Estado vazio (mensagem central) - antes do primeiro "Gerar
    // Dendrograma".
    void clear(const QString &message = QString());

    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    struct Node {
        bool isLeaf = true;
        int leafIndex = -1;
        int left = -1;
        int right = -1;
        double height = 0.0;
        double x = 0.0;
        int clusterLabel = -1; // -1 = acima do corte, regiao neutra
    };

    // Preenche m_nodes[nodeId].x pra todas as folhas alcançáveis a
    // partir de nodeId, na ordem de uma travessia esquerda-depois-direita
    // a partir da raiz - garante que os ramos nunca se cruzam no desenho
    // (mesma convenção de plot.hclust do R).
    void assignLeafOrder(int nodeId, int &nextOrder);

    double heightToY(double height) const;

    QString m_emptyMessage;
    QVector<QString> m_leafNames;
    QVector<Node> m_nodes; // 0..n-1 folhas, n..n+merges-1 fusoes, ultimo = raiz
    double m_maxHeight = 0.0;
    double m_cutHeight = 0.0;
    int m_leafCount = 0;

    static constexpr int kLeafSpacing = 90;
    static constexpr int kLeftMargin = 60;
    static constexpr int kTopMargin = 20;
    static constexpr int kPlotHeight = 340;
    static constexpr int kLabelAreaHeight = 240;
};

#endif // DENDROGRAMVIEW_H
