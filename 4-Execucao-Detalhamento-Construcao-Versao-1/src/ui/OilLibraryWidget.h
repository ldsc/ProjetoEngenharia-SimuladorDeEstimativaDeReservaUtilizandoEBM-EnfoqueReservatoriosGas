#ifndef OILLIBRARYWIDGET_H
#define OILLIBRARYWIDGET_H

#include <QHash>
#include <QStringList>
#include <QWidget>

class GeochemistryService;
class OilService;
class ProfileIntegrationService;
class SampleGroupService;
class QComboBox;
class QFormLayout;
class QFrame;
class QLabel;
class QLineEdit;
class QPushButton;
class QTableWidget;

// Aba "Biblioteca": lista as amostras reais via OilService::getAllOils(),
// numa tabela ordenavel com painel de ficha a direita (dez/2026; antes, grid
// de cards, que passou a ser inviavel com o banco completo).
//
// Barra de busca/filtro: texto livre (nome/pais/bacia/formacao, via
// OilService::searchOils()) combinado com combos de tipo/status
// (OilService::getOilsFiltered() + OilFilter) - os dois metodos ja
// existiam prontos no service desde a Fase 2/3, so sem UI ainda. A
// combinacao dos dois e feita aqui por intersecao de id (ver
// applyFilters()), sem duplicar a logica de match de nenhum dos dois.
//
// "Abrir ficha" (ou clique duplo na linha) abre um QMessageBox
// minimalista com os campos basicos do Oil - nao e a ficha completa (perfil
// geoquimico/imagens ficam pra uma tela maior, a decidir se vale a pena).
//
// "+" Nova Amostra (toolbar) e "Editar" (painel de ficha) abrem
// o mesmo AddOilDialog - vazio ou pre-preenchido - e chamam refresh() se o
// usuario salvar (dialog->exec() == Accepted). "Excluir"
// "Excluir" (painel de ficha) confirma via QMessageBox antes de chamar
// OilService::deleteOil() - o schema tem ON DELETE CASCADE pra
// compostos/razoes/classificacao, a confirmacao avisa disso.
//
// Importacao em lote (out/2026): botao "Importar pasta de cromatogramas"
// (ImportChromatogramsDialog), filtros por operador e por ano da analise
// e uma linha no card com operador/ano/tecnicas - tudo vindo das injecoes
// registradas (ProfileIntegrationService). "+ Nova Amostra", "Ver
// detalhes" e "Editar" abrem a ficha da amostra (OilSheetDialog): dados,
// cromatogramas (anexar pastas .D/arquivos FID e MS), perfis e fotos,
// razoes e compostos.
//
// Sem diagrama formal - uml/classes.puml so cobre dominio/persistencia/
// negocio, nao a camada de interface.
class OilLibraryWidget : public QWidget
{
    Q_OBJECT

public:
    OilLibraryWidget(OilService *oilService, GeochemistryService *geochemistryService,
        ProfileIntegrationService *integrationService, SampleGroupService *groupService, QWidget *parent = nullptr);

public slots:
    // Recarrega o cache do OilService a partir do banco, repopula os
    // combos de filtro (podem ter surgido valores novos) e redesenha o
    // grid - prova que o ciclo completo (banco -> service -> interface)
    // funciona nos dois sentidos, nao so na carga inicial.
    void refresh();

private slots:
    void applyFilters();
    void onAddClicked();
    void onImportClicked();
    void onDetailsRequested(int oilId);
    void onEditRequested(int oilId);
    void onDeleteRequested(int oilId);
    void onSelectionChanged();

private:
    void setupUi();
    void populateFilterCombos();
    int currentOilId() const;
    void showDetails(int oilId);

    void loadAnalysisInfo();

    OilService *m_oilService;
    GeochemistryService *m_geochemistryService;
    ProfileIntegrationService *m_integrationService;
    SampleGroupService *m_groupService;
    QComboBox *m_operatorCombo;
    QComboBox *m_yearCombo;
    QHash<int, QStringList> m_operators;
    QHash<int, int> m_years;
    QHash<int, QStringList> m_techniques;

    QLineEdit *m_searchEdit;
    QComboBox *m_typeCombo;
    QComboBox *m_statusCombo;
    // Tabela ordenavel (uma linha por amostra) + painel de ficha a direita,
    // no padrao lista/ficha dos softwares de engenharia (GEO5): com ~1200
    // amostras, cartoes com tres botoes cada eram inviaveis de navegar.
    QTableWidget *m_table;
    QLabel *m_countLabel;
    QFrame *m_sheet;
    QLabel *m_sheetName;
    QLabel *m_sheetType;
    QFormLayout *m_sheetForm;
    QPushButton *m_detailsButton;
    QPushButton *m_editButton;
    QPushButton *m_deleteButton;
};

#endif // OILLIBRARYWIDGET_H
