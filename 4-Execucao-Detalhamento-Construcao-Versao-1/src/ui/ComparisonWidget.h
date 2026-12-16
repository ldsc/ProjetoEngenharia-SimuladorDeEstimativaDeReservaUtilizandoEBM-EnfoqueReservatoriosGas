#ifndef COMPARISONWIDGET_H
#define COMPARISONWIDGET_H

#include <QVector>
#include <QWidget>

#include <memory>

class Oil;
class OilService;
class ComparisonService;
class QChartView;
class QLabel;
class QListWidget;
class QPushButton;
class QTableWidget;

// Aba "Comparar": marca N amostras numa lista com checkbox (mesmo padrao
// de MultivariateAnalysisWidget::m_oilsList - "Selecionar todos"/"Limpar
// seleção") e monta uma TABELA lado a lado (amostras em coluna, uma
// propriedade por linha - ComparisonWidgetTable.cpp) com todas as
// marcadas, em vez do limite fixo de 2 que a Fase 3 original tinha
// (Planejamento.md registrava isso como "escopo mínimo", nao decisao
// definitiva). Motivo da mudanca: rodando com o banco real do laboratorio
// (58+ amostras), 2 amostras por vez nao serve pro proposito real do
// programa - usuario pediu a expansao explicitamente.
//
// Com EXATAMENTE 2 marcadas, o indice de similaridade automatico de
// ComparisonService::compareOils() (Fase 3, mantido) tambem aparece acima
// da tabela, junto do grafico de barras agrupado (grau API + profundidade,
// ComparisonWidgetChart.cpp, inalterado desde a Fase 9) - os dois so fazem
// sentido par a par (score contra 1 referencia, 2 QBarSet), por isso
// continuam exclusivos do caso N=2 em vez de generalizados pra N (grafico
// de barras com dezenas de series ficaria ilegivel, e um "score de
// similaridade" de N amostras de uma vez nao tem definicao matematica
// unica sem uma decisao de dominio separada - PCA/dendrograma, aba
// "Análise Multivariada", ja cobre esse caso N-a-N de outro jeito). O
// texto de diferencas por propriedade da versao anterior (Ano de
// descoberta/Grau API/Profundidade) foi removido - a tabela ja mostra
// essas 3 (e mais) por amostra, linha a linha, sem precisar de um resumo
// textual redundante.
//
// Sem diagrama formal - uml/classes.puml so cobre dominio/persistencia/
// negocio, nao a camada de interface.
class ComparisonWidget : public QWidget
{
    Q_OBJECT

public:
    explicit ComparisonWidget(OilService *oilService, ComparisonService *comparisonService,
        QWidget *parent = nullptr);

    // Recarrega o cache de OilService e repopula a lista de amostras -
    // chamado por MainWindow::refreshAllTabs() (MainWindowRefresh.cpp),
    // disparado por troca/mesclagem de banco e por OilService::
    // oilsChanged() a cada amostra criada/editada/removida em qualquer
    // aba (OilService.h).
    void refresh();

private slots:
    void onSelectAllOils();
    void onClearOilsSelection();
    void onCompareClicked();

private:
    void setupUi();
    void populateOilsList();
    QVector<int> checkedOilIds() const;

    // ComparisonWidgetTable.cpp - monta/limpa a tabela lado a lado.
    void buildComparisonTable(const QVector<std::shared_ptr<Oil>> &oils);
    void clearComparisonTable();

    // ComparisonWidgetChart.cpp - so chamado quando oils.size() == 2.
    void updateChart(const Oil &oilA, const Oil &oilB);
    void clearChart();

    OilService *m_oilService;
    ComparisonService *m_comparisonService;

    QListWidget *m_oilsList;
    QPushButton *m_selectAllButton;
    QPushButton *m_clearSelectionButton;
    QLabel *m_resultLabel;
    QTableWidget *m_comparisonTable;
    QChartView *m_chartView;
};

#endif // COMPARISONWIDGET_H
