#ifndef SAMPLERUNSPANEL_H
#define SAMPLERUNSPANEL_H

#include <QWidget>

class GeochemistryService;
class ProfileIntegrationService;
class SampleGroupService;
class SampleTraceView;
class QCheckBox;
class QComboBox;
class QTableWidget;

// Aba "Cromatogramas" da ficha da amostra: anexar pastas .D ou arquivos do
// equipamento (FID e MS) a esta amostra, o sinal escolhido desenhado
// (SampleTraceView) e as injecoes registradas.
class SampleRunsPanel : public QWidget
{
    Q_OBJECT

public:
    SampleRunsPanel(ProfileIntegrationService *integrationService, GeochemistryService *geochemistryService,
        SampleGroupService *groupService, QWidget *parent = nullptr);

    void setOil(int oilId, const QString &oilName);

signals:
    // Antes de anexar a uma ficha nova: a ficha salva os dados e chama
    // setOil(); se nao der, o id continua -1 e nada e' anexado.
    void needsSavedOil();
    void dataChanged();

private slots:
    void onAttach();
    void refresh();

private:
    ProfileIntegrationService *m_integrationService;
    SampleTraceView *m_view;
    QComboBox *m_traceCombo;
    QCheckBox *m_peaksCheck;
    QTableWidget *m_table;
    int m_oilId = -1;
    QString m_oilName;
};

#endif // SAMPLERUNSPANEL_H
