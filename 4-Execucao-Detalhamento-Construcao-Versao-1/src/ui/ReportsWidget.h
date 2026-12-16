#ifndef REPORTSWIDGET_H
#define REPORTSWIDGET_H

#include <QWidget>

class OilService;
class ExportService;
class Oil;
class QComboBox;
class QLabel;
class QStackedWidget;

#include <QVector>
#include <memory>

// Aba "Relatorios": escolhe o tipo de relatorio (lista de oleos em
// CSV/JSON, comparacao entre duas amostras, ou estatistico do conjunto),
// seleciona a(s) amostra(s) relevante(s) via combobox (mesmo padrao de
// ComparisonWidget/ClassificationWidget) e dispara a exportacao via
// ExportService, com QFileDialog::getSaveFileName pra escolher o destino.
//
// Escopo minimo (Planejamento.md, Fase 4 - "aba Relatorios"). Sem
// diagrama formal - uml/classes.puml so cobre dominio/persistencia/
// negocio, nao a camada de interface.
class ReportsWidget : public QWidget
{
    Q_OBJECT

public:
    explicit ReportsWidget(OilService *oilService, ExportService *exportService, QWidget *parent = nullptr);

    // Ver racional em ComparisonWidget::refresh() - mesmo padrao.
    void refresh();

private slots:
    void onReportTypeChanged(int index);
    void onExportClicked();

private:
    void setupUi();
    void populateCombos();
    QVector<std::shared_ptr<Oil>> selectedListOils();
    void reportResult(bool ok, const QString &path);

    OilService *m_oilService;
    ExportService *m_exportService;

    QComboBox *m_reportTypeCombo;
    QStackedWidget *m_selectorStack;
    QLabel *m_descriptionLabel = nullptr;
    QComboBox *m_listSampleCombo;
    QComboBox *m_comparisonComboA;
    QComboBox *m_comparisonComboB;
};

#endif // REPORTSWIDGET_H
