#ifndef MULTIVARIATEANALYSISWIDGET_H
#define MULTIVARIATEANALYSISWIDGET_H

#include "HierarchicalClusterService.h"

#include <QWidget>

class DendrogramView;
class OilService;
class PcaService;
class PcaScatterChartView;
class QCheckBox;
class QComboBox;
class QLabel;
class QListWidget;
class QPushButton;
class QSpinBox;
class QTabWidget;

// Aba "Análise Multivariada" da MainWindow (Fase 10) - duas sub-abas
// (PCA e Dendrograma) que reaproveitam a MESMA seleção de amostras/
// razões (listas com checkbox no topo, compartilhadas pelas duas).
//
// Fluxo: usuário marca amostras -> lista de razões em comum entre TODAS
// as marcadas se atualiza sozinha (mesma lógica de interseção usada no
// radar do CorrelationDialog, exposta via PcaService::commonRatios()/
// HierarchicalClusterService::commonRatios() - aqui a variável inteira
// precisa existir em toda amostra selecionada, diferente do radar, que
// só interrompe a série do candidato faltante) -> usuário opcionalmente
// desmarca razões individuais -> "Calcular PCA"/"Gerar Dendrograma"
// calcula só com o que ainda está marcado nos dois lados, na sub-aba
// escolhida.
//
// Menos de 4 amostras ou menos de 2 razões em comum: mensagem clara em
// vez de tentar calcular, nas duas sub-abas (mesmo critério mínimo do
// script R real do laboratório - analisar_conjunto() pula HCA/PCA com
// menos de 4 amostras por "resultado degenerado"; os dois serviços por
// si só aceitam a partir de 2, mas a tela usa o critério mais rigoroso
// do fluxo real).
//
// Sem diagrama formal - uml/classes.puml só cobre domínio/persistência/
// negócio, não a camada de interface (mesmo critério já usado pros
// outros widgets/diálogos).
class MultivariateAnalysisWidget : public QWidget
{
    Q_OBJECT

public:
    MultivariateAnalysisWidget(OilService *oilService, PcaService *pcaService,
        HierarchicalClusterService *clusterService, QWidget *parent = nullptr);

    // Ver racional em ComparisonWidget::refresh() - mesmo padrao. Tambem
    // limpa os graficos de PCA/Dendrograma (resultado calculado era em
    // cima do banco antigo, nao faz mais sentido depois da troca).
    void refresh();

private slots:
    void onSelectAllOils();
    void onClearOilsSelection();
    void onOilsSelectionChanged();
    void onCalculatePca();
    void onGenerateDendrogram();

private:
    void setupUi();
    QWidget *setupPcaTab();
    QWidget *setupDendrogramTab();
    void populateOilsList();

    // Recalcula a interseção de razões a partir das amostras atualmente
    // marcadas em m_oilsList e repopula m_ratiosList (todas marcadas por
    // padrão - qualquer desmarcação manual anterior não atravessa, ver
    // MultivariateAnalysisWidgetPca.cpp).
    void refreshRatiosList();

    QVector<int> checkedOilIds() const;
    QVector<QString> checkedRatioFormulas() const;

    // Limpa o gráfico de PCA com mensagem central e atualiza
    // m_pcaStatusLabel - usado tanto pro estado inicial quanto pelos
    // guard clauses de onCalculatePca() (ver PcaScatterChartView.h::
    // clearChart()).
    void showPcaEmptyState(const QString &message);

    // Mesma ideia de showPcaEmptyState(), pro DendrogramView.
    void showDendrogramEmptyState(const QString &message);

    OilService *m_oilService;
    PcaService *m_pcaService;
    HierarchicalClusterService *m_clusterService;

    QListWidget *m_oilsList;
    QPushButton *m_selectAllOilsButton;
    QPushButton *m_clearOilsButton;
    QListWidget *m_ratiosList;
    QCheckBox *m_imputeCheck = nullptr;

    QTabWidget *m_subTabs;

    // Sub-aba PCA
    QPushButton *m_calculateButton;
    QLabel *m_pcaStatusLabel;
    QLabel *m_varianceLabel;
    PcaScatterChartView *m_chartView;

    // Sub-aba Dendrograma
    QComboBox *m_linkageCombo;
    QSpinBox *m_kSpin;
    QPushButton *m_generateDendrogramButton;
    QLabel *m_dendrogramStatusLabel;
    DendrogramView *m_dendrogramView;
};

#endif // MULTIVARIATEANALYSISWIDGET_H
