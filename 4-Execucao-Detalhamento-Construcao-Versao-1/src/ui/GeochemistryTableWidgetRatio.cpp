// Secao de razoes (Fase 5, parte 2) de GeochemistryTableWidget. Separado
// de GeochemistryTableWidget.cpp/Paste.cpp/Save.cpp so por tamanho de
// arquivo (convencoes do projeto: ~150 linhas) - mesma classe, so a metade "razoes"
// isolada do resto (mesmo padrao de ExportServicePdf.cpp/
// OilRepositoryMapping.cpp).
#include "GeochemistryTableWidget.h"

#include "CompoundMeasurement.h"
#include "GeochemistryService.h"
#include "OilRatio.h"
#include "ProfileIntegrationService.h"
#include "StyleManager.h"
#include "ThemeManager.h"

#include <QAbstractItemView>
#include <QComboBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QSet>
#include <QTimer>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

void GeochemistryTableWidget::setupRatioSection(QVBoxLayout *layout)
{
    auto *ratioTitle = new QLabel(tr("Razões diagnósticas"), this);
    ratioTitle->setStyleSheet(QStringLiteral("font-size: 14px; font-weight: 600;"));
    layout->addWidget(ratioTitle);

    // Editor de formula no estilo do GEO5: a lista de campos (compostos da
    // amostra) insere o nome na formula com duplo clique, e o valor aparece
    // enquanto se digita - sem botao "Calcular".
    auto *editorRow = new QHBoxLayout();
    auto *fields = new QVBoxLayout();
    m_compoundSearch = new QLineEdit(this);
    m_compoundSearch->setPlaceholderText(tr("Compostos da amostra (duplo clique insere)"));
    m_compoundSearch->setClearButtonEnabled(true);
    fields->addWidget(m_compoundSearch);
    m_compoundList = new QListWidget(this);
    m_compoundList->setMinimumHeight(120);
    m_compoundList->setMaximumHeight(260);
    fields->addWidget(m_compoundList);
    editorRow->addLayout(fields, 3);

    auto *formulaCol = new QVBoxLayout();
    // Selecionar uma sugestao so preenche o campo de formula (ver
    // onSuggestedRatioSelected()) - o campo continua editavel livremente,
    // nao ha validacao contra a lista (GeochemistryService::
    // getSuggestedRatios() e so uma lista de apoio).
    m_suggestedRatiosCombo = new QComboBox(this);
    connect(m_suggestedRatiosCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
        this, &GeochemistryTableWidget::onSuggestedRatioSelected);
    formulaCol->addWidget(new QLabel(tr("Sugestões:"), this));
    formulaCol->addWidget(m_suggestedRatiosCombo);
    formulaCol->addWidget(new QLabel(tr("Fórmula:"), this));
    m_formulaEdit = new QLineEdit(this);
    m_formulaEdit->setPlaceholderText(tr("ex.: Ts/(Ts + Tm)"));
    QFont mono = m_formulaEdit->font();
    mono.setFamily(QStringLiteral("monospace"));
    mono.setStyleHint(QFont::Monospace);
    m_formulaEdit->setFont(mono);
    formulaCol->addWidget(m_formulaEdit);
    m_ratioResultLabel = new QLabel(this);
    m_ratioResultLabel->setWordWrap(true);
    formulaCol->addWidget(m_ratioResultLabel);
    formulaCol->addStretch();
    editorRow->addLayout(formulaCol, 3);
    layout->addLayout(editorRow);

    m_previewTimer = new QTimer(this);
    m_previewTimer->setSingleShot(true);
    m_previewTimer->setInterval(250);
    connect(m_previewTimer, &QTimer::timeout, this, &GeochemistryTableWidget::updateFormulaPreview);
    connect(m_formulaEdit, &QLineEdit::textChanged, this, &GeochemistryTableWidget::onFormulaChanged);
    connect(m_compoundSearch, &QLineEdit::textChanged, this, [this] { populateCompoundList(); });
    connect(m_compoundList, &QListWidget::itemDoubleClicked, this, [this] { onCompoundActivated(); });

    auto *buttonRow = new QHBoxLayout();
    auto *registerButton = new QPushButton(tr("Registrar razão"), this);
    connect(registerButton, &QPushButton::clicked, this, &GeochemistryTableWidget::onRegisterRatioClicked);
    auto *recalcButton = new QPushButton(tr("Recalcular razões do catálogo"), this);
    recalcButton->setToolTip(tr("Refaz as razões diagnósticas do artigo (catálogo) a partir das áreas gravadas - "
                                "use depois de corrigir uma área à mão. Razões registradas manualmente não são tocadas."));
    connect(recalcButton, &QPushButton::clicked, this, &GeochemistryTableWidget::onRecalculateCatalogRatios);
    buttonRow->addStretch();
    buttonRow->addWidget(registerButton);
    buttonRow->addWidget(recalcButton);
    layout->addLayout(buttonRow);

    m_ratioTable = new QTableWidget(this);
    m_ratioTable->setColumnCount(RatioColumnCount);
    m_ratioTable->setHorizontalHeaderLabels({tr("Fórmula"), tr("Valor"), tr("Finalidade")});
    // Finalidade (texto longo, "Biomarker Guide ...") e' quem estica - antes
    // a Formula esticava e a Finalidade saia cortada em "Biomarker ...".
    m_ratioTable->horizontalHeader()->setSectionResizeMode(RatioColumnFormula, QHeaderView::ResizeToContents);
    m_ratioTable->horizontalHeader()->setSectionResizeMode(RatioColumnValue, QHeaderView::ResizeToContents);
    m_ratioTable->horizontalHeader()->setSectionResizeMode(RatioColumnPurpose, QHeaderView::Stretch);
    m_ratioTable->verticalHeader()->setVisible(false);
    m_ratioTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    // Duplo clique numa razao ja registrada leva a formula ao editor.
    connect(m_ratioTable, &QTableWidget::cellDoubleClicked, this, [this](int row, int) {
        if (auto *item = m_ratioTable->item(row, RatioColumnFormula))
            m_formulaEdit->setText(item->text());
    });
    // Mesmo ajuste da tabela de compostos acima - listras alternadas no
    // lugar da grade completa (Planejamento.md, Bloco 5).
    m_ratioTable->setShowGrid(false);
    m_ratioTable->setAlternatingRowColors(true);
    layout->addWidget(m_ratioTable, 1);

    populateSuggestedRatiosCombo();
}

// Nomes de composto so servem em formula se nao tiverem operador/parenteses/
// espaco (limite do parser, ver GeochemistryServiceFormula.cpp) - os demais
// aparecem esmaecidos e nao inserem.
void GeochemistryTableWidget::populateCompoundList()
{
    if (!m_compoundList)
        return;
    m_compoundList->clear();
    const int oilId = currentOilId();
    if (oilId < 0)
        return;
    const QString needle = m_compoundSearch->text().trimmed();
    QSet<QString> seen;
    static const QString kBoundary = QStringLiteral("+-*/() \t");
    for (const CompoundMeasurement &m : m_geochemistryService->getCompounds(oilId)) {
        if (m.compoundName.isEmpty() || seen.contains(m.compoundName))
            continue;
        if (!needle.isEmpty() && !m.compoundName.contains(needle, Qt::CaseInsensitive))
            continue;
        seen.insert(m.compoundName);
        auto *item = new QListWidgetItem(QStringLiteral("%1   %2").arg(m.compoundName,
                                             m.area == 0.0 ? tr("n.d.") : QString::number(m.area, 'g', 6)),
            m_compoundList);
        item->setData(Qt::UserRole, m.compoundName);
        bool usable = true;
        for (const QChar &ch : m.compoundName)
            usable = usable && !kBoundary.contains(ch);
        if (!usable) {
            item->setFlags(item->flags() & ~Qt::ItemIsEnabled);
            item->setToolTip(tr("O nome tem espaço, operador ou parênteses e não pode ser usado em fórmulas."));
        }
    }
}

void GeochemistryTableWidget::onCompoundActivated()
{
    auto *item = m_compoundList->currentItem();
    if (!item)
        return;
    m_formulaEdit->insert(item->data(Qt::UserRole).toString());
    m_formulaEdit->setFocus();
}

void GeochemistryTableWidget::onFormulaChanged()
{
    m_previewTimer->start();
}

void GeochemistryTableWidget::updateFormulaPreview()
{
    const QString formula = m_formulaEdit->text().trimmed();
    const QString muted = QStringLiteral("color: %1;").arg(ThemeManager::textSecondary().name());
    if (formula.isEmpty() || currentOilId() < 0) {
        m_ratioResultLabel->setText(QString());
        return;
    }
    const double value = m_geochemistryService->calculateRatio(currentOilId(), formula);
    if (!m_geochemistryService->lastError().isEmpty()) {
        // Formula incompleta enquanto se digita e' normal: erro em tom neutro.
        m_ratioResultLabel->setStyleSheet(muted);
        m_ratioResultLabel->setText(m_geochemistryService->lastError());
        return;
    }
    m_ratioResultLabel->setStyleSheet(
        QStringLiteral("font-size: 16px; font-weight: 600; color: %1;").arg(ThemeManager::accent().name()));
    m_ratioResultLabel->setText(tr("= %1").arg(value, 0, 'g', 6));
}

void GeochemistryTableWidget::populateSuggestedRatiosCombo()
{
    // blockSignals evita disparar onSuggestedRatioSelected() a cada item
    // adicionado (o 1o addItem() sozinho ja fixaria currentIndex em 0).
    m_suggestedRatiosCombo->blockSignals(true);
    m_suggestedRatiosCombo->clear();
    for (const QString &suggestion : m_geochemistryService->getSuggestedRatios())
        m_suggestedRatiosCombo->addItem(suggestion);
    m_suggestedRatiosCombo->setCurrentIndex(-1);
    m_suggestedRatiosCombo->blockSignals(false);
}

void GeochemistryTableWidget::onSuggestedRatioSelected()
{
    if (m_suggestedRatiosCombo->currentIndex() < 0)
        return;
    m_formulaEdit->setText(m_suggestedRatiosCombo->currentText());
}

void GeochemistryTableWidget::onRegisterRatioClicked()
{
    const int oilId = currentOilId();
    if (oilId < 0) {
        m_statusLabel->setText(tr("Selecione uma amostra."));
        return;
    }

    const QString formula = m_formulaEdit->text().trimmed();
    if (formula.isEmpty()) {
        m_statusLabel->setText(tr("Digite ou selecione uma fórmula."));
        return;
    }

    // Sem campo de nome amigavel separado por enquanto - a propria formula
    // serve de nome (escopo minimo desta parte, Planejamento.md).
    if (m_geochemistryService->registerRatio(oilId, formula, formula, false)) {
        m_statusLabel->setText(tr("Razão \"%1\" registrada.").arg(formula));
        m_formulaEdit->clear();
        reloadRatios();
    } else {
        m_statusLabel->setText(tr("Erro ao registrar \"%1\": %2").arg(formula, m_geochemistryService->lastError()));
    }
}

void GeochemistryTableWidget::reloadRatios()
{
    m_ratioTable->setRowCount(0);

    const int oilId = currentOilId();
    if (oilId < 0)
        return;

    const QVector<OilRatio> ratios = m_geochemistryService->getRatios(oilId);
    m_ratioTable->setRowCount(ratios.size());
    for (int row = 0; row < ratios.size(); ++row)
        setRatioRow(row, ratios.at(row));
}

void GeochemistryTableWidget::setRatioRow(int row, const OilRatio &ratio)
{
    m_ratioTable->setItem(row, RatioColumnFormula, new QTableWidgetItem(ratio.formula));
    m_ratioTable->setItem(row, RatioColumnValue, new QTableWidgetItem(QString::number(ratio.value, 'g', 6)));
    // Razao registrada a mao usa a propria formula como nome - nao repete.
    auto *purpose = new QTableWidgetItem(ratio.name == ratio.formula ? QString() : ratio.name);
    purpose->setToolTip(purpose->text());
    m_ratioTable->setItem(row, RatioColumnPurpose, purpose);
}

void GeochemistryTableWidget::onRecalculateCatalogRatios()
{
    const int oilId = currentOilId();
    if (oilId < 0 || !m_integrationService)
        return;
    const int count = m_integrationService->recalculateRatios(oilId);
    m_statusLabel->setText(tr("%1 razão(ões) do catálogo recalculada(s).").arg(count));
    reloadRatios();
}
