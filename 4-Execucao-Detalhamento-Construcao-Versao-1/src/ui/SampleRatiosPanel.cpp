#include "SampleRatiosPanel.h"

#include "CompoundMeasurement.h"
#include "GeochemistryService.h"
#include "OilRatio.h"

#include <QHeaderView>
#include <QLabel>
#include <QSplitter>
#include <QTableWidget>
#include <QVBoxLayout>

namespace {
QTableWidget *makeTable(const QStringList &headers, QWidget *parent)
{
    auto *table = new QTableWidget(parent);
    table->setColumnCount(headers.size());
    table->setHorizontalHeaderLabels(headers);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setSortingEnabled(true);
    table->verticalHeader()->setVisible(false);
    table->horizontalHeader()->setStretchLastSection(true);
    return table;
}

void fill(QTableWidget *table, const QVector<QStringList> &rows)
{
    table->setSortingEnabled(false);
    table->setRowCount(rows.size());
    for (int r = 0; r < rows.size(); ++r)
        for (int c = 0; c < rows.at(r).size(); ++c)
            table->setItem(r, c, new QTableWidgetItem(rows.at(r).at(c)));
    table->resizeColumnsToContents();
    table->setSortingEnabled(true);
}
}

SampleRatiosPanel::SampleRatiosPanel(GeochemistryService *geochemistryService, QWidget *parent)
    : QWidget(parent)
    , m_geochemistryService(geochemistryService)
{
    auto *layout = new QVBoxLayout(this);
    auto *note = new QLabel(tr("Calculado pela integração automática ou vindo da biblioteca de referência. "
                               "Para editar razões e compostos, use a aba Perfil Geoquímico."), this);
    note->setWordWrap(true);
    layout->addWidget(note);
    auto *splitter = new QSplitter(Qt::Vertical, this);
    m_ratios = makeTable({tr("Razão"), tr("Valor"), tr("Finalidade"), tr("Origem")}, splitter);
    m_compounds = makeTable({tr("Técnica"), tr("Família"), tr("Composto"), tr("Área"), tr("Tempo (min)")}, splitter);
    splitter->addWidget(m_ratios);
    splitter->addWidget(m_compounds);
    layout->addWidget(splitter, 1);
}

void SampleRatiosPanel::setOil(int oilId)
{
    QVector<QStringList> ratios, compounds;
    if (oilId >= 0) {
        for (const OilRatio &r : m_geochemistryService->getRatios(oilId))
            ratios.append({r.formula, QString::number(r.value, 'g', 6), r.name,
                r.isManual ? tr("manual/referência") : tr("automática")});
        for (const CompoundMeasurement &c : m_geochemistryService->getCompounds(oilId))
            compounds.append({c.source, c.category, c.compoundName,
                c.area > 0 ? QString::number(c.area, 'f', 0) : tr("n.d."),
                c.retentionTime ? QString::number(*c.retentionTime, 'f', 3) : QString()});
    }
    fill(m_ratios, ratios);
    fill(m_compounds, compounds);
}
