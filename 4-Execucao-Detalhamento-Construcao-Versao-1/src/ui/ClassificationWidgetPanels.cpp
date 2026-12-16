// Montagem e preenchimento dos cards da aba Classificacao - separado de
// ClassificationWidget.cpp so por tamanho de arquivo (convencoes do projeto: ~150
// linhas), mesmo padrao de GeochemistryTableWidgetRatio.cpp etc.
#include "ClassificationWidget.h"

#include "ClassificationResult.h"
#include "ClassificationService.h"
#include "Oil.h"
#include "OilService.h"
#include "StyleManager.h"
#include "ThemeManager.h"

#include <QCompleter>
#include <QKeySequence>
#include <QLineEdit>
#include <algorithm>
#include <QComboBox>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QVBoxLayout>

namespace {
QLabel *valueLabel(QWidget *parent)
{
    auto *label = new QLabel(parent);
    label->setWordWrap(true);
    label->setTextInteractionFlags(Qt::TextSelectableByMouse);
    return label;
}
}

void ClassificationWidget::setupUi()
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(ThemeManager::spacingMD(), ThemeManager::spacingMD(),
        ThemeManager::spacingMD(), ThemeManager::spacingMD());
    layout->setSpacing(ThemeManager::spacing());

    auto *title = new QLabel(tr("Classificação"), this);
    title->setStyleSheet(QStringLiteral("font-size: 18px; font-weight: 600;"));
    layout->addWidget(title);

    auto *intro = new QLabel(tr("Escolha a categoria final de cada amostra. A sugestão pelo grau API é só "
                                "apoio à decisão e nunca é aplicada automaticamente."), this);
    intro->setWordWrap(true);
    intro->setStyleSheet(QStringLiteral("color: %1;").arg(ThemeManager::textSecondary().name()));
    layout->addWidget(intro);

    auto *oilRow = new QHBoxLayout();
    m_oilCombo = new QComboBox(this);
    // Busca por digitacao (qualquer parte do nome): a lista tem mais de mil amostras.
    m_oilCombo->setEditable(true);
    m_oilCombo->setInsertPolicy(QComboBox::NoInsert);
    m_oilCombo->lineEdit()->setPlaceholderText(tr("Digite para buscar a amostra..."));
    if (auto *completer = m_oilCombo->completer()) {
        completer->setFilterMode(Qt::MatchContains);
        completer->setCaseSensitivity(Qt::CaseInsensitive);
        completer->setCompletionMode(QCompleter::PopupCompletion);
    }
    connect(m_oilCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
        this, &ClassificationWidget::onOilSelected);
    oilRow->addWidget(new QLabel(tr("Amostra:"), this));
    oilRow->addWidget(m_oilCombo, 1);
    auto *prevButton = new QPushButton(QStringLiteral("‹"), this);
    auto *nextButton = new QPushButton(QStringLiteral("›"), this);
    prevButton->setToolTip(tr("Amostra anterior (Alt+←)"));
    nextButton->setToolTip(tr("Próxima amostra (Alt+→)"));
    prevButton->setShortcut(QKeySequence(Qt::ALT | Qt::Key_Left));
    nextButton->setShortcut(QKeySequence(Qt::ALT | Qt::Key_Right));
    for (QPushButton *b : {prevButton, nextButton})
        b->setFixedWidth(34);
    connect(prevButton, &QPushButton::clicked, this, [this] {
        m_oilCombo->setCurrentIndex(std::max(0, m_oilCombo->currentIndex() - 1));
    });
    connect(nextButton, &QPushButton::clicked, this, [this] {
        m_oilCombo->setCurrentIndex(std::min(m_oilCombo->count() - 1, m_oilCombo->currentIndex() + 1));
    });
    oilRow->addWidget(prevButton);
    oilRow->addWidget(nextButton);
    layout->addLayout(oilRow);

    auto *cardsRow = new QHBoxLayout();
    cardsRow->setSpacing(ThemeManager::spacing());
    cardsRow->addWidget(setupSampleCard(), 1);
    cardsRow->addWidget(setupDecisionCard(), 1);
    layout->addLayout(cardsRow, 1);
}

QFrame *ClassificationWidget::createCard(const QString &title, QBoxLayout **contentLayout)
{
    auto *card = new QFrame(this);
    card->setObjectName(QStringLiteral("classificationCard"));
    card->setStyleSheet(StyleManager::cardStyleSheet(card->objectName()));
    StyleManager::applyCardShadow(card);

    auto *cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(ThemeManager::spacingMD(), ThemeManager::spacingMD(),
        ThemeManager::spacingMD(), ThemeManager::spacingMD());
    cardLayout->setSpacing(ThemeManager::spacing());

    auto *heading = new QLabel(title, card);
    heading->setStyleSheet(QStringLiteral("font-size: 14px; font-weight: 600;"));
    cardLayout->addWidget(heading);

    *contentLayout = cardLayout;
    return card;
}

QFrame *ClassificationWidget::setupSampleCard()
{
    QBoxLayout *content = nullptr;
    QFrame *card = createCard(tr("Dados da amostra"), &content);

    auto *form = new QFormLayout();
    form->setLabelAlignment(Qt::AlignLeft);
    form->setHorizontalSpacing(ThemeManager::spacingMD());
    m_countryValue = valueLabel(card);
    m_countryValue->setObjectName(QStringLiteral("countryValue"));
    m_basinValue = valueLabel(card);
    m_formationValue = valueLabel(card);
    m_typeValue = valueLabel(card);
    m_statusValue = valueLabel(card);
    m_apiValue = valueLabel(card);
    m_apiValue->setObjectName(QStringLiteral("apiValue"));
    m_depthValue = valueLabel(card);
    m_yearValue = valueLabel(card);
    form->addRow(tr("País:"), m_countryValue);
    form->addRow(tr("Bacia:"), m_basinValue);
    form->addRow(tr("Formação:"), m_formationValue);
    form->addRow(tr("Tipo:"), m_typeValue);
    form->addRow(tr("Status:"), m_statusValue);
    form->addRow(tr("Grau API:"), m_apiValue);
    form->addRow(tr("Profundidade:"), m_depthValue);
    form->addRow(tr("Ano de descoberta:"), m_yearValue);
    content->addLayout(form);

    // Logo abaixo dos dados (informacao relacionada junta), nao no rodape.
    auto *currentHeading = new QLabel(tr("Classificação atual"), card);
    currentHeading->setStyleSheet(QStringLiteral("font-weight: 600; margin-top: 8px;"));
    content->addWidget(currentHeading);
    m_currentClassificationLabel = valueLabel(card);
    m_currentClassificationLabel->setObjectName(QStringLiteral("currentClassification"));
    content->addWidget(m_currentClassificationLabel);

    // Tipo de material pelos cromatogramas (criterios do artigo do MPB) -
    // so com setOriginProvider() ligado (MainWindow).
    m_originBox = new QWidget(card);
    auto *originLayout = new QVBoxLayout(m_originBox);
    originLayout->setContentsMargins(0, 8, 0, 0);
    auto *originHeading = new QLabel(tr("Tipo de material sugerido pelos cromatogramas"), m_originBox);
    originHeading->setStyleSheet(QStringLiteral("font-weight: 600; border: none;"));
    originLayout->addWidget(originHeading);
    m_originLabel = new QLabel(m_originBox);
    m_originLabel->setStyleSheet(QStringLiteral("font-size: 17px; font-weight: 700; color: %1; border: none;")
        .arg(ThemeManager::accent().name()));
    originLayout->addWidget(m_originLabel);
    m_originReasons = valueLabel(m_originBox);
    m_originReasons->setWordWrap(true);
    originLayout->addWidget(m_originReasons);
    auto *originNote = new QLabel(tr("Critérios da seção \"Classification of spilled oils\" do artigo do MPB "
                                     "(Ant/(Ant+P) e 2-MA/ΣMP; perfil de n-alcanos, Pr/nC17 e RES/UCM do GC-FID). "
                                     "Sugestão: confira antes de aplicar."),
        m_originBox);
    originNote->setWordWrap(true);
    originNote->setStyleSheet(QStringLiteral("color: %1; font-size: 12px; border: none;")
        .arg(ThemeManager::textSecondary().name()));
    originLayout->addWidget(originNote);
    m_applyOriginButton = new QPushButton(tr("Usar como tipo da amostra"), m_originBox);
    connect(m_applyOriginButton, &QPushButton::clicked, this, &ClassificationWidget::onApplyOriginType);
    auto *applyRow = new QHBoxLayout();
    applyRow->addWidget(m_applyOriginButton);
    applyRow->addStretch();
    originLayout->addLayout(applyRow);
    m_originBox->setVisible(false);
    content->addWidget(m_originBox);

    content->addStretch(1);
    return card;
}

void ClassificationWidget::showOriginSuggestion(const Oil *oil)
{
    if (!m_originProvider || !oil) {
        m_originBox->setVisible(bool(m_originProvider));
        m_originLabel->setText(QStringLiteral("—"));
        m_originReasons->clear();
        m_applyOriginButton->setEnabled(false);
        return;
    }
    m_originBox->setVisible(true);
    const OilOriginClassifier::Suggestion s = m_originProvider(oil->id());
    m_originLabel->setText(s.label());
    m_originReasons->setText(QStringLiteral("• ") + s.reasons.join(QStringLiteral("\n• ")));
    const QString type = s.oilType();
    m_applyOriginButton->setEnabled(!type.isEmpty() && type != oil->type());
    m_applyOriginButton->setText(type.isEmpty() || type == oil->type()
            ? tr("Usar como tipo da amostra")
            : tr("Usar como tipo da amostra (%1)").arg(type));
}

void ClassificationWidget::onApplyOriginType()
{
    const auto oil = m_oilService->getOilById(m_oilCombo->currentData().toInt());
    if (!oil || !m_originProvider)
        return;
    const QString type = m_originProvider(oil->id()).oilType();
    if (type.isEmpty())
        return;
    Oil edited = *oil;
    edited.setType(type);
    // updateOil emite oilsChanged -> refresh() de todas as abas; a amostra
    // escolhida e' mantida por populateOilCombo().
    if (!m_oilService->updateOil(edited))
        m_statusLabel->setText(m_oilService->lastError());
    else
        m_statusLabel->setText(tr("Tipo alterado para %1.").arg(type));
}

QFrame *ClassificationWidget::setupDecisionCard()
{
    QBoxLayout *content = nullptr;
    QFrame *card = createCard(tr("Classificar"), &content);

    // Sugestao em destaque: faixa com borda de destaque a esquerda e a
    // categoria em fonte grande - antes era uma linha de texto em italico.
    auto *suggestion = new QFrame(card);
    suggestion->setObjectName(QStringLiteral("classificationSuggestion"));
    suggestion->setStyleSheet(QStringLiteral(
        "QFrame#classificationSuggestion { background-color: %1; border: 1px solid %2; "
        "border-left: 4px solid %3; border-radius: %4px; }")
        .arg(ThemeManager::background().name(), ThemeManager::border().name(),
            ThemeManager::accent().name())
        .arg(ThemeManager::cornerRadius()));
    auto *suggestionLayout = new QVBoxLayout(suggestion);
    suggestionLayout->setContentsMargins(ThemeManager::spacingMD(), ThemeManager::spacing(),
        ThemeManager::spacingMD(), ThemeManager::spacing());
    auto *suggestionTitle = new QLabel(tr("Sugestão pelo grau API"), suggestion);
    suggestionTitle->setStyleSheet(QStringLiteral("color: %1;").arg(ThemeManager::textSecondary().name()));
    m_suggestionCategoryLabel = new QLabel(suggestion);
    m_suggestionCategoryLabel->setObjectName(QStringLiteral("suggestionCategory"));
    m_suggestionCategoryLabel->setStyleSheet(QStringLiteral("font-size: 22px; font-weight: 700; color: %1;")
        .arg(ThemeManager::accent().name()));
    m_suggestionBasisLabel = valueLabel(suggestion);
    m_suggestionBasisLabel->setObjectName(QStringLiteral("suggestionBasis"));
    auto *suggestionNote = new QLabel(tr("Apoio à decisão: não é aplicada automaticamente."), suggestion);
    suggestionNote->setWordWrap(true);
    suggestionNote->setStyleSheet(QStringLiteral("color: %1; font-size: 12px;")
        .arg(ThemeManager::textSecondary().name()));
    suggestionLayout->addWidget(suggestionTitle);
    suggestionLayout->addWidget(m_suggestionCategoryLabel);
    suggestionLayout->addWidget(m_suggestionBasisLabel);
    suggestionLayout->addWidget(suggestionNote);
    content->addWidget(suggestion);

    auto *categoryRow = new QHBoxLayout();
    m_categoryCombo = new QComboBox(card);
    for (const QString &category : m_classificationService->getAvailableCategories())
        m_categoryCombo->addItem(category);
    m_categoryCombo->setCurrentIndex(-1);
    m_categoryCombo->setPlaceholderText(tr("Escolha a categoria"));
    categoryRow->addWidget(new QLabel(tr("Categoria final:"), card));
    categoryRow->addWidget(m_categoryCombo, 1);
    content->addLayout(categoryRow);

    content->addWidget(new QLabel(tr("Notas:"), card));
    m_notesEdit = new QPlainTextEdit(card);
    m_notesEdit->setPlaceholderText(tr("Notas (opcional)"));
    content->addWidget(m_notesEdit, 1);

    auto *saveRow = new QHBoxLayout();
    auto *saveButton = new QPushButton(tr("Salvar Classificação"), card);
    connect(saveButton, &QPushButton::clicked, this, &ClassificationWidget::onSaveClicked);
    m_statusLabel = new QLabel(card);
    saveRow->addWidget(saveButton);
    saveRow->addWidget(m_statusLabel, 1);
    content->addLayout(saveRow);
    return card;
}

void ClassificationWidget::showSampleDetails(const Oil *oil)
{
    const QString notInformed = tr("Não informado");
    const auto text = [&notInformed](const QString &value) {
        return value.trimmed().isEmpty() ? notInformed : value;
    };

    m_countryValue->setText(oil ? text(oil->country()) : QString());
    m_basinValue->setText(oil ? text(oil->basin()) : QString());
    m_formationValue->setText(oil ? text(oil->formation()) : QString());
    m_typeValue->setText(oil ? oil->type() : QString());
    m_statusValue->setText(oil ? oil->status() : QString());
    m_apiValue->setText(!oil ? QString()
            : oil->apiGravity() ? tr("%1°").arg(*oil->apiGravity(), 0, 'f', 1)
                                : notInformed);
    m_depthValue->setText(!oil ? QString()
            : oil->depth() ? tr("%1 m").arg(*oil->depth(), 0, 'f', 1)
                           : notInformed);
    m_yearValue->setText(!oil ? QString()
            : oil->discoveryYear() > 0 ? QString::number(oil->discoveryYear())
                                       : notInformed);
    if (!oil)
        m_currentClassificationLabel->clear();
}

void ClassificationWidget::showSuggestion(const Oil *oil)
{
    const QString suggestion = oil ? m_classificationService->suggestCategory(*oil) : QString();
    if (!oil) {
        m_suggestionCategoryLabel->setText(QStringLiteral("—"));
        m_suggestionBasisLabel->setText(tr("Nenhuma amostra selecionada."));
    } else if (suggestion.isEmpty()) {
        m_suggestionCategoryLabel->setText(QStringLiteral("—"));
        m_suggestionBasisLabel->setText(tr("Sem sugestão: grau API não informado."));
    } else {
        m_suggestionCategoryLabel->setText(suggestion);
        m_suggestionBasisLabel->setText(tr("Grau API da amostra: %1°").arg(*oil->apiGravity(), 0, 'f', 1));
    }
}

void ClassificationWidget::showCurrentClassification(int oilId)
{
    const ClassificationResult current = m_classificationService->getClassification(oilId);
    if (current.category.isEmpty()) {
        m_currentClassificationLabel->setText(tr("Ainda não classificada."));
        return;
    }
    m_currentClassificationLabel->setText(current.classifiedAt.isValid()
            ? tr("%1, em %2").arg(current.category,
                  current.classifiedAt.toString(QStringLiteral("dd/MM/yyyy HH:mm")))
            : current.category);
}
