#include "OriginSearchDialog.h"

#include "Oil.h"
#include "OilService.h"
#include "OriginSearchService.h"
#include "SampleGroupService.h"

#include <QComboBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

#include <algorithm>

OriginSearchDialog::OriginSearchDialog(OilService *oilService, GeochemistryService *geochemistryService,
    SampleGroupService *groupService, int initialOilId, QWidget *parent)
    : QDialog(parent)
    , m_oilService(oilService)
    , m_groupService(groupService)
    , m_searchService(new OriginSearchService(oilService, geochemistryService))
    , m_sampleCombo(new QComboBox(this))
    , m_referenceCombo(new QComboBox(this))
    , m_summary(new QLabel(this))
    , m_table(new QTableWidget(0, 7, this))
{
    setWindowTitle(tr("Buscar similaridade e origem"));
    resize(900, 600);
    auto oils = m_oilService->getAllOils();
    std::sort(oils.begin(), oils.end(), [](const auto &a, const auto &b) { return a->name() < b->name(); });
    for (const auto &oil : oils)
        m_sampleCombo->addItem(oil->name(), oil->id());
    m_sampleCombo->setCurrentIndex(std::max(0, m_sampleCombo->findData(initialOilId)));
    m_referenceCombo->addItem(tr("(sem faixa de referência)"), -1);
    for (const SampleGroup &g : m_groupService->getGroups()) {
        m_referenceCombo->addItem(g.name, g.id);
        if (g.isReference && m_referenceCombo->currentIndex() == 0)
            m_referenceCombo->setCurrentIndex(m_referenceCombo->count() - 1);
    }

    auto *form = new QFormLayout;
    form->addRow(tr("Amostra:"), m_sampleCombo);
    form->addRow(tr("Faixa de referência (grupo):"), m_referenceCombo);
    auto *searchButton = new QPushButton(tr("Buscar"), this);
    connect(searchButton, &QPushButton::clicked, this, &OriginSearchDialog::onSearch);

    m_table->setHorizontalHeaderLabels({tr("Amostra"), tr("Tipo"), tr("País"), tr("Bacia"), tr("r"),
        tr("Razões"), tr("Na faixa")});
    m_table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_summary->setWordWrap(true);
    auto *note = new QLabel(tr("Método do artigo: cada razão de similaridade (terpanos, esteranos) é padronizada "
        "sobre todo o banco e a semelhança é o r de Pearson nas razões em comum (mínimo 8). Os óleos de referência "
        "do Biomarker Guide já vêm no banco.") + QLatin1Char(' ')
        + tr("A semelhança é um apoio à interpretação e não comprova a origem; a conclusão cabe ao especialista."), this);
    note->setWordWrap(true);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    auto *layout = new QVBoxLayout(this);
    layout->addLayout(form);
    layout->addWidget(searchButton);
    layout->addWidget(m_summary);
    layout->addWidget(m_table, 1);
    layout->addWidget(note);
    layout->addWidget(buttons);
    if (initialOilId >= 0)
        onSearch();
}

OriginSearchDialog::~OriginSearchDialog()
{
    delete m_searchService;
}

void OriginSearchDialog::onSearch()
{
    QVector<int> refs;
    const int groupId = m_referenceCombo->currentData().toInt();
    for (const SampleGroup &g : m_groupService->getGroups())
        if (g.id == groupId)
            refs = g.oilIds;
    const OriginSearchResult result = m_searchService->search(m_sampleCombo->currentData().toInt(), refs);
    m_table->setRowCount(0);
    if (!result.error.isEmpty()) {
        m_summary->setText(result.error);
        return;
    }
    QString text = result.suggestion;
    if (result.range)
        text += QLatin1Char(' ') + tr("Faixa entre as referências: r de %1 a %2.")
                                       .arg(result.range->first, 0, 'f', 2).arg(result.range->second, 0, 'f', 2);
    m_summary->setText(text);
    m_table->setRowCount(result.matches.size());
    for (int i = 0; i < result.matches.size(); ++i) {
        const SimilarityMatch &m = result.matches.at(i);
        const QStringList cells = {m.name, m.libraryOil ? tr("Referência (Biomarker Guide)") : m.type, m.country,
            m.basin, QString::number(m.r, 'f', 3), QString::number(m.ratioCount),
            result.range ? (m.withinRange ? tr("sim") : tr("não")) : QString()};
        for (int c = 0; c < cells.size(); ++c)
            m_table->setItem(i, c, new QTableWidgetItem(cells.at(c)));
    }
}
