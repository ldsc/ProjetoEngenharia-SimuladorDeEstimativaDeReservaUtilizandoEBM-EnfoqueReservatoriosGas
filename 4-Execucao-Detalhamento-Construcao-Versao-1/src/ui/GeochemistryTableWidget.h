#ifndef GEOCHEMISTRYTABLEWIDGET_H
#define GEOCHEMISTRYTABLEWIDGET_H

#include <QWidget>

#include <optional>

class OilService;
class ProfileIntegrationService;
class GeochemistryService;
class CorrelationService;
class QComboBox;
class QLabel;
class QHBoxLayout;
class QLineEdit;
class QListWidget;
class QTimer;
class QTableWidget;
class QVBoxLayout;
struct CompoundMeasurement;
struct OilRatio;

// Aba "Perfil Geoquimico" (Fase 5 - tabela de compostos + imagens
// [parte 1] e secao de razoes [parte 2], Planejamento.md).
//
// Seletor de amostra no mesmo padrao de ComparisonWidget/
// ClassificationWidget (combobox populado por OilService::getAllOils()).
// Origem (FID/MS) e categoria (texto livre) valem pra leva inteira que
// for colada/salva - nao ha controle por linha.
//
// Colagem em bloco (Ctrl+V, ver GeochemistryTableWidgetPaste.cpp):
// funciona a partir de qualquer uma das 6 colunas de dados brutos (Ret
// Time.. End Time) - cada linha colada vira uma linha NOVA na tabela, com
// a coluna Composto vazia (usuario preenche a mao antes de Salvar; sem
// nome, a linha e ignorada no Salvar - nao vira registro).
//
// Ver GeochemistryTableWidgetSave.cpp para Salvar/anexar imagens,
// GeochemistryTableWidgetRatio.cpp para a secao de razoes (combobox de
// sugestao + formula livre + Calcular/Registrar + tabela de razoes ja
// registradas) e GeochemistryTableWidgetCorrelation.cpp para o botao
// "Correlacionar com outras amostras" (abre CorrelationDialog pra amostra
// selecionada acima - CorrelationService ja existia desde a Fase 5 mas
// nunca tinha sido ligado a nenhuma tela, auditoria da monografia contra
// o codigo).
//
// Sem diagrama formal - uml/classes.puml so cobre dominio/persistencia/
// negocio, nao a camada de interface.
class GeochemistryTableWidget : public QWidget
{
    Q_OBJECT

public:
    explicit GeochemistryTableWidget(OilService *oilService, GeochemistryService *geochemistryService,
        CorrelationService *correlationService, QWidget *parent = nullptr);

    // Ver racional em ComparisonWidget::refresh() - mesmo padrao. Repopular
    // o combo de amostras dispara onOilSelected() -> reloadCompounds()/
    // reloadRatios() pra primeira amostra do banco novo (mesmo mecanismo
    // do 1o addItem() no construtor).
    void refresh();

    // Liga o botao "Recalcular razoes do catalogo" (importacao automatica,
    // out/2026) - depois de corrigir uma area a mao, as razoes do
    // BiomarkerRatioCatalog sao refeitas a partir dos compostos gravados.
    void setProfileIntegrationService(ProfileIntegrationService *service) { m_integrationService = service; }

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private slots:
    void onOilSelected();
    void onSaveClicked();
    void onAttachFidImage();
    void onAttachMsImage();
    void onSuggestedRatioSelected();
    void onFormulaChanged();
    void updateFormulaPreview();
    void onCompoundActivated();
    void onRegisterRatioClicked();
    void onCorrelateClicked();
    void onRecalculateCatalogRatios();

private:
    // Ordem das colunas da tabela de compostos - compartilhado entre
    // GeochemistryTableWidget.cpp/Paste.cpp/Save.cpp (todos membros da
    // mesma classe). So as colunas de ColumnRetentionTime a ColumnEndTime
    // aceitam colagem em bloco (ver pasteBlock()).
    enum Column {
        ColumnCompound = 0,
        ColumnRetentionTime,
        ColumnArea,
        ColumnPeakNumber,
        ColumnWidth,
        ColumnStartTime,
        ColumnEndTime,
        // Familia/fragmentograma (CompoundMeasurement::category) e origem -
        // so leitura; e' o que mostra os biomarcadores separados por
        // familia depois da importacao automatica.
        ColumnCategory,
        ColumnSource,
        ColumnCount
    };

    // Colunas da tabela de razoes ja registradas (GeochemistryTableWidgetRatio.cpp).
    enum RatioColumn {
        RatioColumnFormula = 0,
        RatioColumnValue,
        RatioColumnPurpose,  // OilRatio::name - finalidade nas razoes do catalogo
        RatioColumnCount
    };

    void setupUi();
    void populateOilCombo();
    void reloadCompounds();
    void setRowFromMeasurement(int row, const CompoundMeasurement &measurement);
    void pasteBlock();
    void attachImage(bool isFid);

    void setupRatioSection(QVBoxLayout *layout);
    void populateSuggestedRatiosCombo();
    void populateCompoundList();
    void reloadRatios();
    void setRatioRow(int row, const OilRatio &ratio);

    void setupCorrelationSection(QHBoxLayout *row);

    std::optional<double> cellToDouble(int row, int column) const;
    std::optional<int> cellToInt(int row, int column) const;
    int currentOilId() const;

    OilService *m_oilService;
    GeochemistryService *m_geochemistryService;
    CorrelationService *m_correlationService;

    QComboBox *m_oilCombo;
    QComboBox *m_sourceCombo;
    QLineEdit *m_categoryEdit;
    QTableWidget *m_table;
    QLabel *m_statusLabel;
    QLabel *m_emptyHint = nullptr;

    QComboBox *m_suggestedRatiosCombo;
    QLineEdit *m_formulaEdit;
    QLabel *m_ratioResultLabel;
    // Editor de formula (estilo GEO5): lista de compostos clicaveis + previa
    // do valor enquanto digita (updateFormulaPreview, com atraso de 250 ms).
    QListWidget *m_compoundList = nullptr;
    QLineEdit *m_compoundSearch = nullptr;
    QTimer *m_previewTimer = nullptr;
    QTableWidget *m_ratioTable;
    ProfileIntegrationService *m_integrationService = nullptr;
};

#endif // GEOCHEMISTRYTABLEWIDGET_H
