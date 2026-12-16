#include "ClassificationWidget.h"

#include "ClassificationResult.h"
#include "ClassificationService.h"
#include "Oil.h"
#include "OilService.h"

#include <QComboBox>
#include <QLabel>
#include <QPlainTextEdit>
#include <QSignalBlocker>

ClassificationWidget::ClassificationWidget(OilService *oilService, ClassificationService *classificationService,
    QWidget *parent)
    : QWidget(parent)
    , m_oilService(oilService)
    , m_classificationService(classificationService)
    , m_oilCombo(nullptr)
    , m_countryValue(nullptr)
    , m_basinValue(nullptr)
    , m_formationValue(nullptr)
    , m_typeValue(nullptr)
    , m_statusValue(nullptr)
    , m_apiValue(nullptr)
    , m_depthValue(nullptr)
    , m_yearValue(nullptr)
    , m_currentClassificationLabel(nullptr)
    , m_suggestionCategoryLabel(nullptr)
    , m_suggestionBasisLabel(nullptr)
    , m_categoryCombo(nullptr)
    , m_notesEdit(nullptr)
    , m_statusLabel(nullptr)
{
    setupUi();
    populateOilCombo();
}

void ClassificationWidget::refresh()
{
    populateOilCombo();
}

void ClassificationWidget::setOriginProvider(OriginProvider provider)
{
    m_originProvider = std::move(provider);
    onOilSelected();
}

void ClassificationWidget::populateOilCombo()
{
    // Mantem a amostra escolhida depois de um refresh (ex.: "Usar como
    // tipo da amostra" grava e todas as abas recarregam).
    const QVariant previous = m_oilCombo->currentData();
    {
        const QSignalBlocker blocker(m_oilCombo);
        m_oilCombo->clear();
        for (const auto &oil : m_oilService->getAllOils())
            m_oilCombo->addItem(oil->displayName(), oil->id());
        const int index = previous.isValid() ? m_oilCombo->findData(previous) : -1;
        m_oilCombo->setCurrentIndex(index >= 0 ? index : (m_oilCombo->count() > 0 ? 0 : -1));
    }
    onOilSelected();
}

void ClassificationWidget::onOilSelected()
{
    m_statusLabel->clear();

    const std::shared_ptr<Oil> oil = m_oilCombo->currentIndex() < 0
        ? nullptr
        : m_oilService->getOilById(m_oilCombo->currentData().toInt());

    showSampleDetails(oil.get());
    showSuggestion(oil.get());
    showOriginSuggestion(oil.get());

    if (!oil) {
        m_categoryCombo->setCurrentIndex(-1);
        m_notesEdit->clear();
        return;
    }

    showCurrentClassification(oil->id());
    const ClassificationResult existing = m_classificationService->getClassification(oil->id());
    if (!existing.category.isEmpty()) {
        m_categoryCombo->setCurrentText(existing.category);
        m_notesEdit->setPlainText(existing.notes);
    } else {
        // Sugestao e so uma dica visivel - nunca aplicada automaticamente
        // no dropdown de categoria.
        m_categoryCombo->setCurrentIndex(-1);
        m_notesEdit->clear();
    }
}

void ClassificationWidget::onSaveClicked()
{
    if (m_oilCombo->currentIndex() < 0) {
        m_statusLabel->setText(tr("Selecione uma amostra."));
        return;
    }
    if (m_categoryCombo->currentIndex() < 0) {
        m_statusLabel->setText(tr("Selecione uma categoria."));
        return;
    }

    const int oilId = m_oilCombo->currentData().toInt();
    const QString category = m_categoryCombo->currentText();
    const QString notes = m_notesEdit->toPlainText();

    if (m_classificationService->classifyOil(oilId, category, notes)) {
        m_statusLabel->setText(tr("Classificação salva."));
        showCurrentClassification(oilId);
    } else {
        m_statusLabel->setText(tr("Erro ao salvar: %1").arg(m_classificationService->lastError()));
    }
}
