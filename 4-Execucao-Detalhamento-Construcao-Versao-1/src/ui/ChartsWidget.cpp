#include "ChartsWidget.h"

#include "BiomarkerRatioCatalog.h"
#include "ChartTemplates.h"
#include "FigureExporter.h"
#include "FigureRenderer.h"
#include "GeochemistryService.h"
#include "MultivariateMatrixBuilder.h"
#include "PcaService.h"
#include "Oil.h"
#include "OilRatio.h"
#include "OilService.h"
#include "RatioPlotView.h"
#include "SampleGroupService.h"
#include "SampleGroupsDialog.h"
#include "ThemeManager.h"

#include <QCheckBox>
#include <QComboBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QScrollArea>
#include <QSet>
#include <QVBoxLayout>

namespace {
const QString kCustomScatter = QStringLiteral("custom");
const QString kCustomBars = QStringLiteral("custom_bars");
}

ChartsWidget::ChartsWidget(OilService *oilService, GeochemistryService *geochemistryService,
    SampleGroupService *groupService, ProfileIntegrationService *integrationService, PcaService *pcaService,
    QWidget *parent)
    : QWidget(parent)
    , m_oilService(oilService)
    , m_geochemistryService(geochemistryService)
    , m_groupService(groupService)
    , m_integrationService(integrationService)
    , m_pcaService(pcaService)
{
    setupUi();
    refresh();
}

void ChartsWidget::setupUi()
{
    auto *layout = new QHBoxLayout(this);
    layout->setContentsMargins(ThemeManager::spacingMD(), ThemeManager::spacingMD(), ThemeManager::spacingMD(),
        ThemeManager::spacingMD());
    auto *side = new QVBoxLayout();
    auto *title = new QLabel(tr("Gráficos"), this);
    title->setStyleSheet(QStringLiteral("font-size: 18px; font-weight: 600;"));
    side->addWidget(title);
    side->addWidget(new QLabel(tr("Grupos de amostras:"), this));
    m_groupList = new QListWidget(this);
    m_groupList->setMaximumHeight(180);
    connect(m_groupList, &QListWidget::itemChanged, this, &ChartsWidget::redraw);
    side->addWidget(m_groupList);
    m_ungroupedCheck = new QCheckBox(tr("Incluir amostras sem grupo (cinza)"), this);
    connect(m_ungroupedCheck, &QCheckBox::toggled, this, &ChartsWidget::redraw);
    side->addWidget(m_ungroupedCheck);
    auto *manage = new QPushButton(tr("Gerenciar grupos..."), this);
    connect(manage, &QPushButton::clicked, this, &ChartsWidget::onManageGroups);
    side->addWidget(manage);

    side->addWidget(new QLabel(tr("Figura:"), this));
    m_figureCombo = new QComboBox(this);
    QString lastCategory;
    for (const FigureSpec &spec : ChartTemplates::all()) {
        if (spec.category != lastCategory) {
            if (!lastCategory.isEmpty())
                m_figureCombo->insertSeparator(m_figureCombo->count());
            lastCategory = spec.category;
        }
        m_figureCombo->addItem(spec.title, spec.id);
    }
    m_figureCombo->insertSeparator(m_figureCombo->count());
    m_figureCombo->addItem(tr("Personalizado: razão × razão"), kCustomScatter);
    m_figureCombo->addItem(tr("Personalizado: barras por amostra"), kCustomBars);
    connect(m_figureCombo, &QComboBox::currentIndexChanged, this, &ChartsWidget::redraw);
    side->addWidget(m_figureCombo);

    m_customBox = new QWidget(this);
    auto *form = new QFormLayout(m_customBox);
    form->setContentsMargins(0, 0, 0, 0);
    m_xCombo = new QComboBox(m_customBox);
    m_yCombo = new QComboBox(m_customBox);
    for (const BiomarkerRatio &r : BiomarkerRatioCatalog::ratios()) {
        m_xCombo->addItem(r.name);
        m_yCombo->addItem(r.name);
    }
    m_xCombo->setCurrentText(QStringLiteral("Pr/Ph"));
    m_yCombo->setCurrentText(QStringLiteral("DBT/P"));
    m_logX = new QCheckBox(tr("log"), m_customBox);
    m_logY = new QCheckBox(tr("log"), m_customBox);
    for (QComboBox *c : {m_xCombo, m_yCombo})
        connect(c, &QComboBox::currentIndexChanged, this, &ChartsWidget::redraw);
    for (QCheckBox *c : {m_logX, m_logY})
        connect(c, &QCheckBox::toggled, this, &ChartsWidget::redraw);
    auto *xRow = new QHBoxLayout();
    xRow->addWidget(m_xCombo, 1);
    xRow->addWidget(m_logX);
    auto *yRow = new QHBoxLayout();
    yRow->addWidget(m_yCombo, 1);
    yRow->addWidget(m_logY);
    form->addRow(tr("X:"), xRow);
    form->addRow(tr("Y:"), yRow);
    side->addWidget(m_customBox);

    m_labelsCheck = new QCheckBox(tr("Mostrar nomes das amostras"), this);
    connect(m_labelsCheck, &QCheckBox::toggled, this, &ChartsWidget::redraw);
    side->addWidget(m_labelsCheck);
    m_description = new QLabel(this);
    m_description->setWordWrap(true);
    m_description->setStyleSheet(QStringLiteral("color: %1;").arg(ThemeManager::textSecondary().name()));
    side->addWidget(m_description);
    side->addStretch();
    auto *exportButton = new QPushButton(tr("Exportar figura (PNG/SVG/PDF)..."), this);
    connect(exportButton, &QPushButton::clicked, this, &ChartsWidget::onExport);
    side->addWidget(exportButton);

    auto *sideWidget = new QWidget(this);
    sideWidget->setLayout(side);
    sideWidget->setFixedWidth(320);
    layout->addWidget(sideWidget);
    // Rolagem vertical: figuras com muitas linhas de paineis (ex.: radar
    // por grupo) nao sao espremidas abaixo da escala 1:1 da exportacao.
    m_view = new RatioPlotView(this);
    auto *scroll = new QScrollArea(this);
    scroll->setWidget(m_view);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    layout->addWidget(scroll, 1);
}

void ChartsWidget::refresh()
{
    populateGroups();
    redraw();
}

void ChartsWidget::populateGroups()
{
    QSet<int> unchecked;
    for (int i = 0; i < m_groupList->count(); ++i)
        if (m_groupList->item(i)->checkState() == Qt::Unchecked)
            unchecked.insert(m_groupList->item(i)->data(Qt::UserRole).toInt());
    m_groupList->blockSignals(true);
    m_groupList->clear();
    for (const SampleGroup &g : m_groupService->getGroups()) {
        QPixmap swatch(14, 14);
        swatch.fill(QColor(g.color));
        auto *item = new QListWidgetItem(QIcon(swatch), QStringLiteral("%1 (%2)").arg(g.name).arg(g.oilIds.size()), m_groupList);
        item->setData(Qt::UserRole, g.id);
        item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
        item->setCheckState(unchecked.contains(g.id) ? Qt::Unchecked : Qt::Checked);
    }
    m_groupList->blockSignals(false);
}

FigureSpec ChartsWidget::currentSpec() const
{
    const QString id = m_figureCombo->currentData().toString();
    if (id == kCustomScatter)
        return ChartTemplates::custom(m_xCombo->currentText(), m_yCombo->currentText(), m_logX->isChecked(), m_logY->isChecked());
    if (id == kCustomBars)
        return ChartTemplates::customBars(m_yCombo->currentText());
    for (const FigureSpec &spec : ChartTemplates::all())
        if (spec.id == id)
            return spec;
    return {};
}

PlotData ChartsWidget::buildData() const
{
    PlotData data;
    data.showLabels = m_labelsCheck->isChecked();
    QSet<int> grouped;
    const QVector<SampleGroup> groups = m_groupService->getGroups();
    for (const SampleGroup &g : groups)
        for (int i = 0; i < m_groupList->count(); ++i)
            if (m_groupList->item(i)->data(Qt::UserRole).toInt() == g.id && m_groupList->item(i)->checkState() == Qt::Checked) {
                data.groups.append({g.name, QColor(g.color), g.isReference, g.oilIds});
                for (int oil : g.oilIds)
                    grouped.insert(oil);
            }
    if (m_ungroupedCheck->isChecked()) {
        PlotGroupData rest{tr("Sem grupo"), QColor(150, 150, 150), false, {}};
        for (const auto &oil : m_oilService->getAllOils())
            if (!grouped.contains(oil->id()))
                rest.oilIds.append(oil->id());
        data.groups.append(rest);
    }
    for (const auto &g : data.groups)
        for (int oil : g.oilIds) {
            if (data.ratios.contains(oil))
                continue;
            QHash<QString, double> values;
            for (const OilRatio &r : m_geochemistryService->getRatios(oil)) {
                values.insert(r.formula, r.value);
                if (r.name.endsWith(BiomarkerRatioCatalog::estimateSuffix()))
                    data.estimated[oil].insert(r.formula);
            }
            data.ratios.insert(oil, values);
            const auto o = m_oilService->getOilById(oil);
            data.names.insert(oil, o ? o->name() : QString::number(oil));
        }
    return data;
}

bool ChartsWidget::addPcaScores(FigureSpec &spec, PlotData &data, QString &error) const
{
    QVector<int> oilIds;
    for (const auto &g : data.groups)
        for (int oil : g.oilIds)
            if (!oilIds.contains(oil))
                oilIds.append(oil);
    const bool previous = MultivariateMatrixBuilder::imputeMissing();
    MultivariateMatrixBuilder::setImputeMissing(true);
    const auto result = m_pcaService->computePca(oilIds, spec.panels.first().axes);
    MultivariateMatrixBuilder::setImputeMissing(previous);
    if (!result) {
        error = m_pcaService->lastError();
        return false;
    }
    for (int i = 0; i < result->oilIds.size(); ++i) {
        data.ratios[result->oilIds.at(i)].insert(QStringLiteral("PC1"), result->scores.at(i).value(0));
        data.ratios[result->oilIds.at(i)].insert(QStringLiteral("PC2"), result->scores.at(i).value(1));
    }
    PanelSpec &panel = spec.panels.first();
    panel.xLabel = tr("PC1 (%1%)").arg(100 * result->explainedVarianceRatio.value(0), 0, 'f', 1);
    panel.yLabel = tr("PC2 (%1%)").arg(100 * result->explainedVarianceRatio.value(1), 0, 'f', 1);
    spec.description = tr("%1 amostras, %2 razões; %3 célula(s) preenchida(s) com a média da coluna.")
                           .arg(result->oilIds.size()).arg(result->usedRatios.size())
                           .arg(MultivariateMatrixBuilder::lastImputedCells());
    return true;
}

void ChartsWidget::redraw()
{
    FigureSpec spec = currentSpec();
    const QString id = m_figureCombo->currentData().toString();
    m_customBox->setVisible(id == kCustomScatter || id == kCustomBars);
    m_xCombo->setEnabled(id == kCustomScatter);
    m_description->setText(spec.description);
    PlotData data = buildData();
    if (data.groups.isEmpty()) {
        m_view->setMessage(tr("Nenhum grupo marcado. Use \"Gerenciar grupos...\" para criar grupos de amostras "
                              "(ou marque \"Incluir amostras sem grupo\")."));
        return;
    }
    if (spec.id == QLatin1String("pca")) {
        QString error;
        if (!addPcaScores(spec, data, error)) {
            m_view->setMessage(tr("PCA não calculada: %1").arg(error));
            return;
        }
        m_description->setText(spec.description);
    }
    m_view->setFigure(spec, data);
}

void ChartsWidget::onManageGroups()
{
    SampleGroupsDialog dialog(m_oilService, m_groupService, m_integrationService, this);
    dialog.exec();
    refresh();
}

void ChartsWidget::onExport()
{
    if (m_view->spec().panels.isEmpty())
        return;
    const FigureSpec spec = m_view->spec();
    const PlotData data = m_view->data();
    const QSizeF size = FigureRenderer::naturalSize(spec, data);
    const QString path = FigureExporter::exportWithDialog(this, spec.id, size,
        [&](QPainter &painter, const QRectF &rect) { FigureRenderer::paint(painter, rect, spec, data); });
    if (!path.isEmpty())
        QMessageBox::information(this, tr("Exportar figura"), tr("Figura salva em %1").arg(path));
}
