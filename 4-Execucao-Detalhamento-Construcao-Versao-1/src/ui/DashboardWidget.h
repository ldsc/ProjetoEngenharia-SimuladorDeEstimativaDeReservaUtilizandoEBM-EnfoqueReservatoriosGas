#ifndef DASHBOARDWIDGET_H
#define DASHBOARDWIDGET_H

#include <QVector>
#include <QWidget>

#include <memory>

class Oil;

class DistributionChartView;
class OilService;
class ProfileIntegrationService;
class QComboBox;
class QTableWidget;
class PieChartView;
class QHBoxLayout;
class QLabel;
class QShowEvent;
class QVBoxLayout;
class StatisticsService;

// Aba "Dashboard" (Fase 9) - primeira aba da MainWindow, resumo rapido do
// banco. So leitura, sem CRUD proprio - todos os numeros vem de
// OilService/StatisticsService, os mesmos usados pelas outras abas.
//
// 4 cards de contagem (Total de Oleos, Frescos/Biodegradados, Bacias
// Catalogadas, Formacoes Identificadas) + 2 graficos: distribuicao por
// bacia em barras (DistributionChartView, reusado da aba Estatisticas -
// nao existe uma classe de grafico de barras separada so pra isso) e por
// tipo em pizza (PieChartView, novo - primeira pizza do projeto,
// companheiro de DistributionChartView).
//
// Redesenha ao ganhar foco: showEvent() dispara toda vez que a pagina vira
// a aba ativa (QTabWidget mostra/esconde paginas via QStackedWidget
// internamente, cada troca de aba e um show()/hide() de verdade) - mesmo
// efeito de "atualizar ao trocar de aba" sem MainWindow precisar saber
// disso. So rele o cache do OilService, nao o banco (achado C5: a recarga
// do cache fica so em MainWindow::refreshAllTabs()). Tambem via
// OilService::oilsChanged() (OilService.h, MainWindow::refreshAllTabs()) -
// sem botao "Atualizar" proprio, virou redundante depois do sinal existir
// (ver OilLibraryWidget::setupUi()).
//
// Fora de escopo (pedido explicito, Planejamento.md): feed de "atividade
// recente" (nao existe log de acoes no sistema - decisao separada se um
// dia fizer falta) e qualquer coisa envolvendo CNN/PCA (nao existem no
// projeto).
//
// Colecao do laboratorio (out/2026, DashboardWidgetLab.cpp): injecoes
// importadas, operadores, cobertura FID/GC-MS, analises por ano e por
// operador e alertas de qualidade da integracao (deriva de linha de base,
// colisao de picos, amostra sem alguma das tecnicas).
//
// Sem diagrama formal - uml/classes.puml so cobre dominio/persistencia/
// negocio, nao a camada de interface.
class DashboardWidget : public QWidget
{
    Q_OBJECT

public:
    DashboardWidget(OilService *oilService, StatisticsService *statisticsService,
        ProfileIntegrationService *integrationService, QWidget *parent = nullptr);

public slots:
    void refresh();

protected:
    void showEvent(QShowEvent *event) override;

private:
    void setupUi();
    void updateDisplay();
    QLabel *addSummaryCard(QHBoxLayout *row, const QString &title);
    void setupLabSection(QVBoxLayout *layout);
    void updateLabSection(const QVector<std::shared_ptr<Oil>> &oils);
    // As n categorias mais frequentes + othersLabel ("Outras" se vazio)
    // com a soma do resto.
    static QMap<QString, int> topNWithOthers(const QMap<QString, int> &distribution, int n,
        const QString &othersLabel = QString());

    OilService *m_oilService;
    StatisticsService *m_statisticsService;

    QLabel *m_totalOilsValue;
    QLabel *m_statusValue;
    QLabel *m_basinsValue;
    QLabel *m_formationsValue;

    DistributionChartView *m_basinChart;
    QLabel *m_basinNote = nullptr;
    PieChartView *m_typeChart;

    ProfileIntegrationService *m_integrationService;
    QLabel *m_runsValue = nullptr;
    QLabel *m_operatorsValue = nullptr;
    QLabel *m_coverageValue = nullptr;
    QLabel *m_alertsValue = nullptr;
    DistributionChartView *m_yearChart = nullptr;
    PieChartView *m_operatorChart = nullptr;
    // Alertas da colecao: tabela filtravel por categoria (antes, lista de
    // frases longas - 1470 com o banco completo, quase todas "realinhado").
    struct LabAlert { QString category; QString sample; QString detail; QString full; bool needsCheck; };
    void fillAlertTable();
    QTableWidget *m_alertTable = nullptr;
    QComboBox *m_alertFilter = nullptr;
    QVector<LabAlert> m_alerts;
};

#endif // DASHBOARDWIDGET_H
