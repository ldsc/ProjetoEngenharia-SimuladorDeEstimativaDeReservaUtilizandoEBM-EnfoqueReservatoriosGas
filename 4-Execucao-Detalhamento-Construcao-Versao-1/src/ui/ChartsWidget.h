#ifndef CHARTSWIDGET_H
#define CHARTSWIDGET_H

#include "FigureSpec.h"

#include <QWidget>

class GeochemistryService;
class OilService;
class PcaService;
class ProfileIntegrationService;
class RatioPlotView;
class SampleGroupService;
class QCheckBox;
class QComboBox;
class QLabel;
class QListWidget;
class QWidget;

// Aba "Graficos": o usuario marca os grupos de amostras, escolhe uma das
// figuras do artigo (ChartTemplates) ou monta uma razao x razao, e exporta
// em PNG/SVG/PDF. As razoes vem de oil_ratios - as registradas pela
// importacao automatica (BiomarkerRatioCatalog) e as manuais. Grupos:
// SampleGroupService ("Gerenciar grupos...").
class ChartsWidget : public QWidget
{
    Q_OBJECT

public:
    ChartsWidget(OilService *oilService, GeochemistryService *geochemistryService, SampleGroupService *groupService,
        ProfileIntegrationService *integrationService, PcaService *pcaService, QWidget *parent = nullptr);

public slots:
    void refresh();

private slots:
    void onManageGroups();
    void onExport();
    void redraw();

private:
    void setupUi();
    void populateGroups();
    FigureSpec currentSpec() const;
    PlotData buildData() const;
    // Figura "pca": calcula PC1/PC2 das amostras dos grupos marcados e
    // grava como razoes "PC1"/"PC2" em data; ajusta os rotulos dos eixos.
    bool addPcaScores(FigureSpec &spec, PlotData &data, QString &error) const;

    OilService *m_oilService;
    GeochemistryService *m_geochemistryService;
    SampleGroupService *m_groupService;
    ProfileIntegrationService *m_integrationService;
    PcaService *m_pcaService;
    QListWidget *m_groupList;
    QCheckBox *m_ungroupedCheck;
    QComboBox *m_figureCombo;
    QWidget *m_customBox;
    QComboBox *m_xCombo;
    QComboBox *m_yCombo;
    QCheckBox *m_logX;
    QCheckBox *m_logY;
    QCheckBox *m_labelsCheck;
    QLabel *m_description;
    RatioPlotView *m_view;
};

#endif // CHARTSWIDGET_H
