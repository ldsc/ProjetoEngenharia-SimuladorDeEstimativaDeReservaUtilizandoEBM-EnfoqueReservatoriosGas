#ifndef ORIGINSEARCHDIALOG_H
#define ORIGINSEARCHDIALOG_H

#include <QDialog>

class GeochemistryService;
class OilService;
class OriginSearchService;
class SampleGroupService;
class QComboBox;
class QLabel;
class QTableWidget;

// Ferramentas > "Buscar similaridade e origem": escolhe uma amostra e
// mostra as do banco mais parecidas (r de Pearson nas razoes de
// similaridade padronizadas - OriginSearchService), a faixa do grupo de
// referencia escolhido e a origem sugerida pelos 5 mais parecidos.
class OriginSearchDialog : public QDialog
{
    Q_OBJECT

public:
    OriginSearchDialog(OilService *oilService, GeochemistryService *geochemistryService,
        SampleGroupService *groupService, int initialOilId = -1, QWidget *parent = nullptr);
    ~OriginSearchDialog() override;

private slots:
    void onSearch();

private:
    OilService *m_oilService;
    SampleGroupService *m_groupService;
    OriginSearchService *m_searchService;
    QComboBox *m_sampleCombo;
    QComboBox *m_referenceCombo;
    QLabel *m_summary;
    QTableWidget *m_table;
};

#endif // ORIGINSEARCHDIALOG_H
