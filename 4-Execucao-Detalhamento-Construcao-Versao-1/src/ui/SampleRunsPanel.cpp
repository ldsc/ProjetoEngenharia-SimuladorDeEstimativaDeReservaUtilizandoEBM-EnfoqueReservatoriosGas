#include "SampleRunsPanel.h"

#include "ChromatogramsWidget.h"
#include "ImportChromatogramsDialog.h"
#include "ProfileIntegrationService.h"
#include "SampleTraceView.h"

#include <QCheckBox>
#include <QComboBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

SampleRunsPanel::SampleRunsPanel(ProfileIntegrationService *integrationService,
    GeochemistryService *geochemistryService, SampleGroupService *groupService, QWidget *parent)
    : QWidget(parent)
    , m_integrationService(integrationService)
{
    auto *layout = new QVBoxLayout(this);
    auto *top = new QHBoxLayout();
    auto *attach = new QPushButton(tr("Anexar cromatogramas (pasta .D ou arquivos FID/MS)..."), this);
    connect(attach, &QPushButton::clicked, this, &SampleRunsPanel::onAttach);
    top->addWidget(attach);
    top->addStretch();
    top->addWidget(new QLabel(tr("Sinal:"), this));
    m_traceCombo = new QComboBox(this);
    for (const auto &option : ChromatogramsWidget::traceOptions())
        m_traceCombo->addItem(option.label);
    top->addWidget(m_traceCombo);
    m_peaksCheck = new QCheckBox(tr("Picos integrados"), this);
    top->addWidget(m_peaksCheck);
    layout->addLayout(top);
    m_view = new SampleTraceView(integrationService, geochemistryService, groupService, this);
    layout->addWidget(m_view, 3);
    layout->addWidget(new QLabel(tr("<b>Injeções registradas</b> (★ = escolhida e integrada)"), this));
    m_table = new QTableWidget(this);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->verticalHeader()->setVisible(false);
    layout->addWidget(m_table, 2);
    auto redraw = [this] { m_view->display(m_oilId, m_traceCombo->currentIndex(), m_peaksCheck->isChecked()); };
    connect(m_traceCombo, &QComboBox::currentIndexChanged, this, redraw);
    connect(m_peaksCheck, &QCheckBox::toggled, this, redraw);
}

void SampleRunsPanel::setOil(int oilId, const QString &oilName)
{
    m_oilId = oilId;
    m_oilName = oilName;
    refresh();
}

void SampleRunsPanel::onAttach()
{
    if (m_oilId < 0)
        emit needsSavedOil();
    if (m_oilId < 0)
        return;
    ImportChromatogramsDialog dialog(m_integrationService, this);
    dialog.setTargetOil(m_oilId, m_oilName);
    dialog.exec();
    refresh();
    emit dataChanged();
}

void SampleRunsPanel::refresh()
{
    const QStringList headers = {QString(), tr("Arquivo"), tr("Técnica"), tr("Nome no equipamento"), tr("Operador"),
        tr("Ano da análise"), tr("Data no equipamento"), tr("Método"), tr("Deriva"), tr("Observações")};
    m_table->clear();
    m_table->setColumnCount(headers.size());
    m_table->setHorizontalHeaderLabels(headers);
    const QVector<ChromatogramRun> runs = m_oilId >= 0 ? m_integrationService->getRuns(m_oilId) : QVector<ChromatogramRun>();
    m_table->setRowCount(runs.size());
    for (int r = 0; r < runs.size(); ++r) {
        const ChromatogramRun &run = runs.at(r);
        const QStringList cells = {run.isSelected ? QStringLiteral("★") : QString(), run.fileName,
            run.fraction.isEmpty() ? run.technique : run.technique + QLatin1Char(' ') + run.fraction, run.sampleName,
            run.operatorName, run.analysisYear > 0 ? QString::number(run.analysisYear) : QString(),
            run.acquiredAt.isValid() ? run.acquiredAt.toString(QStringLiteral("dd/MM/yyyy HH:mm")) : QString(),
            run.method, run.baselineDrift ? QString::number(*run.baselineDrift, 'f', 3) : QString(), run.notes};
        for (int c = 0; c < cells.size(); ++c) {
            auto *item = new QTableWidgetItem(cells.at(c));
            item->setToolTip(cells.at(c));
            m_table->setItem(r, c, item);
        }
    }
    m_table->resizeColumnsToContents();
    m_table->horizontalHeader()->setStretchLastSection(true);
    m_view->display(m_oilId, m_traceCombo->currentIndex(), m_peaksCheck->isChecked());
}
