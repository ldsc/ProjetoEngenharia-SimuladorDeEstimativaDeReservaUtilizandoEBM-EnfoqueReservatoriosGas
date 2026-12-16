#ifndef ADDOILDIALOG_H
#define ADDOILDIALOG_H

#include <QDialog>

#include <memory>

class Oil;
class OilService;
class QComboBox;
class QDialogButtonBox;
class QDoubleSpinBox;
class QLineEdit;
class QSpinBox;

// Dialogo de cadastro/edicao de amostra de oleo (QDialog), unico dialogo
// reaproveitado pros dois modos: oilToEdit nulo (padrao) = modo cadastro,
// Salvar chama OilService::addOil(); oilToEdit preenchido = modo edicao,
// formulario pre-populado, Salvar chama OilService::updateOil(). So os
// campos basicos de Oil.h - fidImage/msImage (cromatogramas) ficam de fora,
// isso ja vive em GeochemistryTableWidget.
//
// Validacao reaproveita Oil::isValid() (nome nao vazio, tipo/status no
// dominio de Oil::validTypes()/validStatuses()). Os itens dos combos vem
// dessas mesmas listas; em modo edicao, um valor da amostra que nao esteja
// nelas e' acrescentado ao combo e selecionado (achado C2 - nunca trocado
// em silencio pelo primeiro item), e o Salvar recusa com aviso ate o
// usuario escolher um valor valido.
//
// depth/apiGravity sao QDoubleSpinBox com o valor minimo mostrando o texto
// especial "Nao informado" (Qt: setSpecialValueText()) - mesma ideia do
// optional<double> de Oil.h sem precisar de um checkbox separado. O ano de
// descoberta (QSpinBox) segue o mesmo padrao: minimo = "Nao informado",
// gravado como 0 (convencao de Oil::discoveryYear, ja usada pela Biblioteca,
// Exportacao e Comparar) - antes o minimo era 1900 e salvar sem mexer
// gravava 1900. latitude/longitude sao double simples em Oil.h (nao
// optional) - 0.0/0.0 ja e a convencao existente de "sem localizacao" (StaticMapView::
// plotOils pula o marcador quando os dois sao 0), entao o campo comeca em
// 0.0 e isso basta pra representar "nao informado" sem logica extra aqui.
//
// Sem diagrama formal - uml/classes.puml so cobre dominio/persistencia/
// negocio, nao a camada de interface.
class AddOilDialog : public QDialog
{
    Q_OBJECT

public:
    explicit AddOilDialog(OilService *oilService, std::shared_ptr<Oil> oilToEdit = nullptr,
        QWidget *parent = nullptr);

    // Embutido na ficha da amostra (OilSheetDialog): sem os botoes proprios;
    // a ficha chama save(). Depois do primeiro save() de um cadastro novo, o
    // formulario passa a editar a amostra criada.
    void setEmbedded();
    bool save();
    std::shared_ptr<Oil> savedOil() const { return m_editingOil; }
    // Embutido, Esc nao pode esconder o formulario dentro da ficha.
    void reject() override;

private slots:
    void onSaveClicked();

private:
    void setupUi();
    void populateFromOil(const Oil &oil);
    Oil buildOilFromForm() const;

    OilService *m_oilService;
    std::shared_ptr<Oil> m_editingOil; // nulo em modo cadastro

    QLineEdit *m_nameEdit;
    QLineEdit *m_countryEdit;
    QLineEdit *m_basinEdit;
    QLineEdit *m_formationEdit;
    QComboBox *m_typeCombo;
    QComboBox *m_statusCombo;
    QSpinBox *m_yearSpin;
    QDoubleSpinBox *m_depthSpin;
    QDoubleSpinBox *m_apiSpin;
    QDoubleSpinBox *m_latitudeSpin;
    QDoubleSpinBox *m_longitudeSpin;
    QDialogButtonBox *m_buttons = nullptr;
    bool m_embedded = false;
};

#endif // ADDOILDIALOG_H
