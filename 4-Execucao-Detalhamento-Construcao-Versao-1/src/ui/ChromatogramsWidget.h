#ifndef CHROMATOGRAMSWIDGET_H
#define CHROMATOGRAMSWIDGET_H

#include "ChromatogramGridRenderer.h"

#include <QHash>
#include <QWidget>

class GeochemistryService;
class OilService;
class ProfileIntegrationService;
class SampleGroupService;
class QCheckBox;
class QComboBox;
class QDoubleSpinBox;
class QFormLayout;
class QLabel;
class QLineEdit;
class QListWidget;
class QSpinBox;

// Aba "Cromatogramas": monta a grade de cromatogramas das amostras
// marcadas (FID ou um ion do GC-MS, janela de tempo, colunas), com a
// opcao de pintar os picos integrados para conferir a integracao
// automatica, e a grade de fotos das amostras - as duas exportaveis em
// PNG/SVG/PDF no formato das figuras do artigo. Os sinais vem do proprio
// banco (chromatogram_runs.trace), nao da pasta original.
class ChromatogramsWidget : public QWidget
{
    Q_OBJECT

public:
    ChromatogramsWidget(OilService *oilService, GeochemistryService *geochemistryService,
        SampleGroupService *groupService, ProfileIntegrationService *integrationService, QWidget *parent = nullptr);

    // Sinais com a janela padrao de cada um - tambem usados na ficha da
    // amostra (SampleRunsPanel).
    struct TraceOption { QString label; QString technique; QString fraction; int channel; double start; double end; };
    static QVector<TraceOption> traceOptions();

public slots:
    void refresh();

private slots:
    void onTraceChanged();
    void onGroupFilterChanged();
    void onImportPhotos();
    void onExport();
    void updatePreview();

private:
    void setupUi();
    QVector<GridEntry> buildEntries() const;
    GridOptions options() const;
    OverlayOptions overlayOptions() const;
    bool photosMode() const;
    bool overlayMode() const;
    void onModeChanged();

    OilService *m_oilService;
    GeochemistryService *m_geochemistryService;
    SampleGroupService *m_groupService;
    ProfileIntegrationService *m_integrationService;
    QComboBox *m_modeCombo;
    QComboBox *m_groupFilter;
    QLineEdit *m_searchEdit = nullptr;
    QListWidget *m_sampleList;
    QCheckBox *m_onlyWithRuns = nullptr;
    QLabel *m_countLabel = nullptr;
    bool m_autoSelected = false;
    QComboBox *m_traceCombo;
    QDoubleSpinBox *m_startSpin;
    QDoubleSpinBox *m_endSpin;
    QSpinBox *m_columnsSpin;
    QCheckBox *m_peaksCheck;
    QComboBox *m_normCombo = nullptr;
    QFormLayout *m_form = nullptr;
    QWidget *m_preview;
    mutable QHash<QString, Chromatogram> m_cache;
};

#endif // CHROMATOGRAMSWIDGET_H
