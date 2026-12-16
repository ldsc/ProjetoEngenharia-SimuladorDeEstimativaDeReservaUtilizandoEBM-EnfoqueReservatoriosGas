#include "ChromatogramsWidget.h"

#include "Oil.h"
#include "OilService.h"
#include "ProfileIntegrationService.h"
#include "ProfileReference.h"
#include "SampleGroupService.h"
#include "ThemeManager.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPainter>
#include <QPushButton>
#include <QScrollArea>
#include <QSpinBox>
#include <QSplitter>
#include <QVBoxLayout>

namespace {
// Previa: desenha a grade na largura disponivel, altura proporcional.
class GridPreview : public QWidget
{
public:
    std::function<void(QPainter &, const QRectF &)> paintFn;
    std::function<double(double)> heightFor;
    explicit GridPreview(QWidget *parent) : QWidget(parent) {}
    void relayout() { setMinimumHeight(heightFor ? static_cast<int>(heightFor(width())) : 400); update(); }

protected:
    void resizeEvent(QResizeEvent *) override { relayout(); }
    void paintEvent(QPaintEvent *) override
    {
        QPainter painter(this);
        if (paintFn)
            paintFn(painter, QRectF(rect()));
    }
};
}

QVector<ChromatogramsWidget::TraceOption> ChromatogramsWidget::traceOptions()
{
    QVector<TraceOption> options;
    options.append({tr("GC-FID (óleo total)"), QStringLiteral("FID"), QString(), Chromatogram::kFidChannel, 20.0, 60.0});
    // Janela padrao de cada ion: dos tempos de referencia +-0,8 min.
    const QVector<QPair<QString, int>> ions = {{QStringLiteral("F1"), 85}, {QStringLiteral("F1"), 183},
        {QStringLiteral("F1"), 191}, {QStringLiteral("F1"), 217}, {QStringLiteral("F1"), 259}, {QStringLiteral("F1"), 123},
        {QStringLiteral("F2"), 178}, {QStringLiteral("F2"), 192}, {QStringLiteral("F2"), 198}, {QStringLiteral("F2"), 231},
        {QStringLiteral("F2"), 253}, {QStringLiteral("F2"), 191}, {QStringLiteral("F2"), 142}, {QStringLiteral("F2"), 156}};
    for (const auto &ion : ions) {
        double lo = 1e9, hi = 0;
        QString family;
        for (const auto &c : ProfileReference::msCompounds(ion.first))
            if (c.ion == ion.second) {
                lo = std::min(lo, c.rt - c.left);
                hi = std::max(hi, c.rt + c.right);
                family = c.family;
            }
        options.append({QStringLiteral("%1 - %2").arg(ion.first, family), QStringLiteral("MS"), ion.first, ion.second,
            std::floor(lo - 0.8), std::ceil(hi + 0.8)});
    }
    return options;
}

ChromatogramsWidget::ChromatogramsWidget(OilService *oilService, GeochemistryService *geochemistryService,
    SampleGroupService *groupService, ProfileIntegrationService *integrationService, QWidget *parent)
    : QWidget(parent)
    , m_oilService(oilService)
    , m_geochemistryService(geochemistryService)
    , m_groupService(groupService)
    , m_integrationService(integrationService)
{
    setupUi();
    refresh();
}

void ChromatogramsWidget::setupUi()
{
    auto *layout = new QHBoxLayout(this);
    layout->setContentsMargins(ThemeManager::spacingMD(), ThemeManager::spacingMD(), ThemeManager::spacingMD(),
        ThemeManager::spacingMD());
    auto *side = new QVBoxLayout();
    m_modeCombo = new QComboBox(this);
    m_modeCombo->addItems({tr("Grade de cromatogramas"), tr("Grade de fotos"), tr("Sobreposição (overlay)"),
        tr("Cascata (empilhados)")});
    connect(m_modeCombo, &QComboBox::currentIndexChanged, this, &ChromatogramsWidget::onModeChanged);
    side->addWidget(m_modeCombo);
    m_groupFilter = new QComboBox(this);
    connect(m_groupFilter, &QComboBox::currentIndexChanged, this, &ChromatogramsWidget::onGroupFilterChanged);
    side->addWidget(m_groupFilter);
    m_sampleList = new QListWidget(this);
    connect(m_sampleList, &QListWidget::itemChanged, this, &ChromatogramsWidget::updatePreview);
    // Busca combinada com o filtro de grupo (onGroupFilterChanged aplica
    // os dois) - por isso nao usa ListSearchFilter, que mexeria sozinho
    // no setHidden das linhas.
    m_searchEdit = new QLineEdit(this);
    m_searchEdit->setPlaceholderText(tr("Buscar amostra..."));
    m_searchEdit->setClearButtonEnabled(true);
    connect(m_searchEdit, &QLineEdit::textChanged, this, &ChromatogramsWidget::onGroupFilterChanged);
    side->addWidget(m_searchEdit);
    // Com o banco completo, ~300 amostras nao tem cromatograma (oleos de
    // referencia so com razoes): esconde-las por padrao.
    m_onlyWithRuns = new QCheckBox(tr("Só amostras com cromatograma"), this);
    m_onlyWithRuns->setChecked(true);
    connect(m_onlyWithRuns, &QCheckBox::toggled, this, &ChromatogramsWidget::onGroupFilterChanged);
    side->addWidget(m_onlyWithRuns);
    side->addWidget(m_sampleList, 1);
    m_countLabel = new QLabel(this);
    m_countLabel->setStyleSheet(QStringLiteral("color: %1; font-size: 12px;").arg(ThemeManager::textSecondary().name()));
    side->addWidget(m_countLabel);
    auto *checkRow = new QHBoxLayout();
    auto *all = new QPushButton(tr("Marcar todas"), this);
    auto *none = new QPushButton(tr("Nenhuma"), this);
    connect(all, &QPushButton::clicked, this, [this] {
        m_sampleList->blockSignals(true);
        for (int i = 0; i < m_sampleList->count(); ++i)
            if (!m_sampleList->item(i)->isHidden())
                m_sampleList->item(i)->setCheckState(Qt::Checked);
        m_sampleList->blockSignals(false);
        updatePreview();
    });
    connect(none, &QPushButton::clicked, this, [this] {
        m_sampleList->blockSignals(true);
        for (int i = 0; i < m_sampleList->count(); ++i)
            m_sampleList->item(i)->setCheckState(Qt::Unchecked);
        m_sampleList->blockSignals(false);
        updatePreview();
    });
    checkRow->addWidget(all);
    checkRow->addWidget(none);
    side->addLayout(checkRow);

    auto *form = new QFormLayout();
    m_traceCombo = new QComboBox(this);
    for (const TraceOption &o : traceOptions())
        m_traceCombo->addItem(o.label);
    connect(m_traceCombo, &QComboBox::currentIndexChanged, this, &ChromatogramsWidget::onTraceChanged);
    form->addRow(tr("Sinal:"), m_traceCombo);
    m_startSpin = new QDoubleSpinBox(this);
    m_endSpin = new QDoubleSpinBox(this);
    for (QDoubleSpinBox *s : {m_startSpin, m_endSpin}) {
        s->setRange(0, 200);
        s->setDecimals(1);
        s->setSuffix(tr(" min"));
        connect(s, &QDoubleSpinBox::valueChanged, this, &ChromatogramsWidget::updatePreview);
    }
    auto *window = new QHBoxLayout();
    window->addWidget(m_startSpin);
    window->addWidget(m_endSpin);
    form->addRow(tr("Janela:"), window);
    m_columnsSpin = new QSpinBox(this);
    m_columnsSpin->setRange(1, 10);
    m_columnsSpin->setValue(3);
    connect(m_columnsSpin, &QSpinBox::valueChanged, this, &ChromatogramsWidget::updatePreview);
    form->addRow(tr("Colunas:"), m_columnsSpin);
    m_normCombo = new QComboBox(this);
    m_normCombo->addItem(tr("Ao máximo de cada perfil"), 0);
    m_normCombo->addItem(tr("Sinal absoluto (mesma escala)"), 1);
    connect(m_normCombo, &QComboBox::currentIndexChanged, this, &ChromatogramsWidget::updatePreview);
    form->addRow(tr("Normalização:"), m_normCombo);
    m_form = form;
    side->addLayout(form);
    m_peaksCheck = new QCheckBox(tr("Pintar picos integrados (conferência)"), this);
    connect(m_peaksCheck, &QCheckBox::toggled, this, &ChromatogramsWidget::updatePreview);
    side->addWidget(m_peaksCheck);
    auto *photos = new QPushButton(tr("Importar fotos de uma pasta..."), this);
    connect(photos, &QPushButton::clicked, this, &ChromatogramsWidget::onImportPhotos);
    side->addWidget(photos);
    auto *exportButton = new QPushButton(tr("Exportar (PNG/SVG/PDF)..."), this);
    connect(exportButton, &QPushButton::clicked, this, &ChromatogramsWidget::onExport);
    side->addWidget(exportButton);
    auto *sideWidget = new QWidget(this);
    sideWidget->setLayout(side);
    // 360 em vez de 320: nomes das referencias ("Algeria - Trias, Hassi
    // Messaoud (Peters et al. 2005)") saiam cortados; o nome inteiro fica
    // tambem na dica (tooltip) de cada linha.
    sideWidget->setMinimumWidth(300);
    sideWidget->setMaximumWidth(520);
    auto *split = new QSplitter(Qt::Horizontal, this);
    split->setChildrenCollapsible(false);
    split->addWidget(sideWidget);
    layout->addWidget(split, 1);

    auto *scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    auto *preview = new GridPreview(scroll);
    preview->paintFn = [this](QPainter &p, const QRectF &r) {
        const QVector<GridEntry> entries = buildEntries();
        if (entries.isEmpty()) {
            p.setPen(ThemeManager::textSecondary());
            p.drawText(r, Qt::AlignCenter | Qt::TextWordWrap,
                tr("Marque uma ou mais amostras na lista para ver os cromatogramas."));
            return;
        }
        if (overlayMode())
            ChromatogramGridRenderer::paintOverlay(p, r, entries, overlayOptions());
        else if (photosMode())
            ChromatogramGridRenderer::paintPhotos(p, r, entries, m_columnsSpin->value(), QString());
        else
            ChromatogramGridRenderer::paintChromatograms(p, r, entries, options());
    };
    preview->heightFor = [this](double width) {
        int n = 0;
        for (int i = 0; i < m_sampleList->count(); ++i)
            n += m_sampleList->item(i)->checkState() == Qt::Checked;
        if (overlayMode())
            return ChromatogramGridRenderer::overlayHeight(n, m_modeCombo->currentIndex() == 3) * width / 900.0;
        return ChromatogramGridRenderer::suggestedHeight(n, m_columnsSpin->value(), photosMode()) * width / 900.0;
    };
    m_preview = preview;
    scroll->setWidget(preview);
    split->addWidget(scroll);
    split->setStretchFactor(0, 0);
    split->setStretchFactor(1, 1);
    split->setSizes({380, 1200});
    onModeChanged();
    onTraceChanged();
}
