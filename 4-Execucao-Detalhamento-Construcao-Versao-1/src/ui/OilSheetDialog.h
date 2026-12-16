#ifndef OILSHEETDIALOG_H
#define OILSHEETDIALOG_H

#include <QDialog>

#include <memory>

class AddOilDialog;
class GeochemistryService;
class Oil;
class OilService;
class ProfileIntegrationService;
class SampleGroupService;
class SamplePhotosPanel;
class SampleRatiosPanel;
class SampleRunsPanel;
class QLabel;
class QTabWidget;

// Ficha da amostra (Biblioteca: nova, detalhes, editar): tudo da amostra
// num lugar so, em abas - Ficha (dados do oleo, AddOilDialog embutido),
// Cromatogramas (anexar pastas .D/arquivos FID e MS, sinais e injecoes),
// Perfis e fotos (imagens marcadas por sinal) e Razoes e compostos.
// Cadastro novo: anexar algo salva a ficha antes.
class OilSheetDialog : public QDialog
{
    Q_OBJECT

public:
    enum Tab { DataTab = 0, ChromatogramsTab, PhotosTab, RatiosTab };

    OilSheetDialog(OilService *oilService, GeochemistryService *geochemistryService,
        ProfileIntegrationService *integrationService, SampleGroupService *groupService,
        std::shared_ptr<Oil> oil = nullptr, QWidget *parent = nullptr);

    void setCurrentTab(Tab tab);

private slots:
    void onSave();
    void ensureSaved();
    void reloadPanels();

private:
    void updateHeader();

    OilService *m_oilService;
    std::shared_ptr<Oil> m_oil;
    AddOilDialog *m_form;
    SampleRunsPanel *m_runs;
    SamplePhotosPanel *m_photos;
    SampleRatiosPanel *m_ratios;
    QTabWidget *m_tabs;
    QLabel *m_header;
};

#endif // OILSHEETDIALOG_H
