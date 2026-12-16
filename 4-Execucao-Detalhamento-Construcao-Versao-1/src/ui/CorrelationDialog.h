#ifndef CORRELATIONDIALOG_H
#define CORRELATIONDIALOG_H

#include <QDialog>

class CorrelationRadarChartView;
class CorrelationService;
class GeochemistryService;
class OilService;
class QLabel;
class QListWidget;
class QRadioButton;
class QSpinBox;
class QTableWidget;

// Dialogo "Correlacionar com outras amostras" (QDialog), aberto por um
// botao na aba Perfil Geoquimico (GeochemistryTableWidget) pra amostra
// atualmente selecionada la - nao vira aba propria, e uma acao ligada ao
// perfil de uma amostra especifica (mesma decisao de escopo de
// AddOilDialog: dialogo modal em vez de mais uma aba na MainWindow).
//
// So visualiza - todo o calculo e de CorrelationService::findCorrelatedOils(),
// que ja existia desde a Fase 5 mas nunca tinha sido ligado a nenhuma tela
// (auditoria da monografia contra o codigo - Planejamento.md).
//
// Base "Razões" popula a lista de biomarcadores com
// GeochemistryService::getSuggestedRatios() + as formulas ja registradas
// na amostra base (sem duplicar); base "Áreas brutas" popula com os nomes
// de composto ja cadastrados na amostra base (getCompounds()). Trocar de
// base limpa e repopula a lista - selecoes anteriores nao atravessam (sao
// espacos diferentes: nome de composto x formula de razao).
//
// Sem diagrama formal - uml/classes.puml so cobre dominio/persistencia/
// negocio, nao a camada de interface.
class CorrelationDialog : public QDialog
{
    Q_OBJECT

public:
    CorrelationDialog(OilService *oilService, GeochemistryService *geochemistryService,
        CorrelationService *correlationService, int baseOilId, QWidget *parent = nullptr);

private slots:
    void onBaseChanged();
    void onSearchClicked();

private:
    enum ResultColumn {
        ColumnOil = 0,
        ColumnAverageRSD,
        ColumnExcludedBiomarkers,
        ColumnCount
    };

    void setupUi();
    void populateBiomarkerList();
    QString selectedBase() const;

    OilService *m_oilService;
    GeochemistryService *m_geochemistryService;
    CorrelationService *m_correlationService;
    int m_baseOilId;

    QRadioButton *m_ratioRadio;
    QRadioButton *m_areaRadio;
    QListWidget *m_biomarkerList;
    QSpinBox *m_topNSpin;
    QTableWidget *m_resultTable;
    QLabel *m_statusLabel;
    CorrelationRadarChartView *m_radarChart;
};

#endif // CORRELATIONDIALOG_H
