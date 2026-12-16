#ifndef CLASSIFICATIONWIDGET_H
#define CLASSIFICATIONWIDGET_H

#include "OilOriginClassifier.h"

#include <QWidget>

#include <functional>

class ClassificationService;
class Oil;
class OilService;
class QBoxLayout;
class QComboBox;
class QFormLayout;
class QFrame;
class QLabel;
class QPlainTextEdit;
class QPushButton;

// Aba "Classificacao": escolhe uma amostra via combobox (populado a
// partir de OilService::getAllOils()), mostra a sugestao de
// ClassificationService::suggestCategory() como dica visivel (nao aplica
// sozinho), deixa o usuario escolher a categoria final num dropdown fixo
// (getAvailableCategories()) + notas opcionais, e grava com
// classifyOil(). Se a amostra ja tiver classificacao (getClassification()),
// pre-seleciona a categoria e preenche as notas em vez de deixar vazio.
//
// Layout (revisao de usabilidade, set/2026 - antes era um formulario de
// cinco linhas no meio de uma aba quase vazia, com a sugestao numa linha
// em italico): seletor de amostra na largura toda e dois cards lado a lado
// ocupando a altura restante - "Dados da amostra" (campos-chave + a
// classificacao atual, com data) e "Classificar" (sugestao em destaque,
// categoria final, notas em varias linhas, Salvar). Montagem dos cards em
// ClassificationWidgetPanels.cpp, so por tamanho de arquivo.
//
// Escopo minimo (Planejamento.md, Fase 3 - "aba Classificacao"). Sem
// diagrama formal - uml/classes.puml so cobre dominio/persistencia/
// negocio, nao a camada de interface.
//
// IMPORTANTE (ver ClassificationService/convencoes do projeto): a sugestao e so uma
// dica de apoio - nunca aplicada automaticamente. Quem decide e grava a
// categoria final e sempre o usuario, pelo dropdown + botao Salvar.
class ClassificationWidget : public QWidget
{
    Q_OBJECT

public:
    explicit ClassificationWidget(OilService *oilService, ClassificationService *classificationService,
        QWidget *parent = nullptr);

    // Ver racional em ComparisonWidget::refresh() - mesmo padrao.
    void refresh();

    // Liga o quadro "Tipo de material sugerido" (OilOriginClassifier, pelos
    // cromatogramas integrados - MainWindow passa
    // ProfileIntegrationService::suggestOrigin). Sem ele o quadro fica
    // escondido; funcao em vez do servico para a aba nao depender da
    // integracao inteira (tst_ClassificationWidget monta so os dois servicos).
    using OriginProvider = std::function<OilOriginClassifier::Suggestion(int oilId)>;
    void setOriginProvider(OriginProvider provider);

private slots:
    void onOilSelected();
    void onSaveClicked();

private:
    void setupUi();
    QFrame *createCard(const QString &title, QBoxLayout **contentLayout);
    QFrame *setupSampleCard();
    QFrame *setupDecisionCard();
    void populateOilCombo();
    void showSampleDetails(const Oil *oil);
    void showSuggestion(const Oil *oil);
    void showCurrentClassification(int oilId);
    void showOriginSuggestion(const Oil *oil);
    void onApplyOriginType();

    OilService *m_oilService;
    ClassificationService *m_classificationService;

    QComboBox *m_oilCombo;

    // Card "Dados da amostra"
    QLabel *m_countryValue;
    QLabel *m_basinValue;
    QLabel *m_formationValue;
    QLabel *m_typeValue;
    QLabel *m_statusValue;
    QLabel *m_apiValue;
    QLabel *m_depthValue;
    QLabel *m_yearValue;
    QLabel *m_currentClassificationLabel;
    QWidget *m_originBox = nullptr;
    QLabel *m_originLabel = nullptr;
    QLabel *m_originReasons = nullptr;
    QPushButton *m_applyOriginButton = nullptr;
    OriginProvider m_originProvider;

    // Card "Classificar"
    QLabel *m_suggestionCategoryLabel;
    QLabel *m_suggestionBasisLabel;
    QComboBox *m_categoryCombo;
    QPlainTextEdit *m_notesEdit;
    QLabel *m_statusLabel;
};

#endif // CLASSIFICATIONWIDGET_H
