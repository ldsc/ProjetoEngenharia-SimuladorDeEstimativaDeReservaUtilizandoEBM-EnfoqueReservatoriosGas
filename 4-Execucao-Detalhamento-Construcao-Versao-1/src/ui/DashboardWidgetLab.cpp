// Secao "colecao do laboratorio" do Dashboard (injecoes importadas,
// operadores, cobertura, analises por ano/operador, alertas). Separado de
// DashboardWidget.cpp so por tamanho de arquivo (convencoes do projeto: ~150 linhas).
#include "DashboardWidget.h"

#include "DistributionChartView.h"
#include "Oil.h"
#include "PieChartView.h"
#include "ProfileIntegrationService.h"
#include "ThemeManager.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QComboBox>
#include <QHeaderView>
#include <QRegularExpression>
#include <QSet>
#include <QSignalBlocker>
#include <QTableWidget>
#include <QVBoxLayout>

void DashboardWidget::setupLabSection(QVBoxLayout *layout)
{
    auto *heading = new QLabel(tr("Coleção do laboratório (cromatogramas importados)"), this);
    heading->setStyleSheet(QStringLiteral("font-size: 15px; font-weight: 600;"));
    layout->addWidget(heading);
    auto *cards = new QHBoxLayout();
    cards->setSpacing(ThemeManager::spacing());
    m_runsValue = addSummaryCard(cards, tr("Injeções registradas / integradas"));
    m_operatorsValue = addSummaryCard(cards, tr("Operadores"));
    m_coverageValue = addSummaryCard(cards, tr("Amostras com FID / GC-MS F1 / F2"));
    m_alertsValue = addSummaryCard(cards, tr("Alertas de qualidade"));
    layout->addLayout(cards);

    auto *row = new QHBoxLayout();
    row->setSpacing(ThemeManager::spacing());
    auto column = [&](const QString &title, QWidget *widget) {
        auto *box = new QVBoxLayout();
        auto *label = new QLabel(title, this);
        label->setStyleSheet(QStringLiteral("font-size: 14px; font-weight: 600;"));
        box->addWidget(label);
        box->addWidget(widget, 1);
        row->addLayout(box, 1);
    };
    m_yearChart = new DistributionChartView(this);
    m_yearChart->setSortByLabel(true);  // anos em ordem cronologica
    m_operatorChart = new PieChartView(this);
    auto *alertBox = new QWidget(this);
    auto *alertLayout = new QVBoxLayout(alertBox);
    alertLayout->setContentsMargins(0, 0, 0, 0);
    m_alertFilter = new QComboBox(alertBox);
    connect(m_alertFilter, &QComboBox::currentIndexChanged, this, &DashboardWidget::fillAlertTable);
    alertLayout->addWidget(m_alertFilter);
    m_alertTable = new QTableWidget(0, 3, alertBox);
    m_alertTable->setHorizontalHeaderLabels({tr("Amostra"), tr("Categoria"), tr("Detalhe")});
    m_alertTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_alertTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_alertTable->setAlternatingRowColors(true);
    m_alertTable->setShowGrid(false);
    m_alertTable->verticalHeader()->hide();
    m_alertTable->verticalHeader()->setDefaultSectionSize(22);
    m_alertTable->horizontalHeader()->setStretchLastSection(true);
    m_alertTable->setColumnWidth(0, 130);
    m_alertTable->setColumnWidth(1, 120);
    alertLayout->addWidget(m_alertTable, 1);
    column(tr("Injeções por ano de análise"), m_yearChart);
    column(tr("Injeções por operador"), m_operatorChart);
    column(tr("Alertas (conferir na aba Cromatogramas)"), alertBox);
    layout->addLayout(row, 1);
}

void DashboardWidget::updateLabSection(const QVector<std::shared_ptr<Oil>> &oils)
{
    if (!m_runsValue)
        return;
    QHash<int, QString> names;
    for (const auto &oil : oils)
        names.insert(oil->id(), oil->name());
    const QVector<ChromatogramRun> runs = m_integrationService->getAllRuns();
    int integrated = 0;
    QMap<QString, int> byYear, byOperator;
    QSet<int> fid, f1, f2;
    m_alerts.clear();
    for (const ChromatogramRun &run : runs) {
        byYear[run.analysisYear > 0 ? QString::number(run.analysisYear) : tr("sem data")]++;
        byOperator[run.operatorName.isEmpty() ? tr("não informado") : run.operatorName]++;
        if (!run.isSelected)
            continue;
        ++integrated;
        (run.technique == QLatin1String("FID") ? fid : run.fraction == QLatin1String("F2") ? f2 : f1).insert(run.oilId);
        // So o que pede conferencia: deriva de linha de base, colisao de
        // pico e realinhamento por n-alcanos. O aviso de assinatura 183/85 do
        // Pr/Ph fica so na ficha da amostra (dispara nas referencias tambem -
        // ver MsPeakIntegrator).
        QStringList realign, others;
        for (const QString &note : run.notes.split(QStringLiteral("; "), Qt::SkipEmptyParts)) {
            if (note.contains(QLatin1String("183/85")))
                continue;
            (note.contains(QLatin1String("deslocados")) || note.contains(QStringLiteral("série de n-alcanos")) ? realign
                                                                                                           : others)
                << note;
        }
        const QString name = names.value(run.oilId);
        const QString tech = run.fraction.isEmpty() ? run.technique : run.technique + QLatin1Char(' ') + run.fraction;
        if (!realign.isEmpty()) {
            // "deslocados -0.02 min (escala ...)" + "(19 casados)" -> resumo curto.
            const QString all = realign.join(QStringLiteral("; "));
            const QRegularExpression shift(QStringLiteral("deslocados\\s+([-+]?[0-9.,]+)\\s*min"));
            const QRegularExpression matched(QStringLiteral("\\((\\d+) casados\\)"));
            QStringList parts;
            if (auto m = shift.match(all); m.hasMatch())
                parts << tr("deslocamento %1 min").arg(m.captured(1));
            if (auto m = matched.match(all); m.hasMatch())
                parts << tr("%1 n-alcanos casados").arg(m.captured(1));
            m_alerts.append({tr("Realinhado"), QStringLiteral("%1 (%2)").arg(name, tech),
                parts.isEmpty() ? all : parts.join(QStringLiteral(" · ")), all, false});
        }
        for (const QString &note : others) {
            const bool drift = note.contains(QLatin1String("deriva"));
            m_alerts.append({drift ? tr("Linha de base") : tr("Colisão de picos"), QStringLiteral("%1 (%2)").arg(name, tech),
                note, note, true});
        }
    }
    for (const auto &oil : oils) {
        if (oil->type() == QStringLiteral("Combustível"))
            continue;
        const QString signature = m_integrationService->refinedSignature(oil->id());
        if (!signature.isEmpty())
            m_alerts.append({tr("Refinado/combustível"), oil->name(),
                tr("perfil %1, cadastrada como %2").arg(signature, oil->type()),
                tr("%1: perfil de óleo refinado/combustível (%2), cadastrada como %3")
                    .arg(oil->name(), signature, oil->type()),
                true});
    }
    for (int oil : fid)
        if (!f1.contains(oil))
            m_alerts.append({tr("Sem GC-MS F1"), names.value(oil), tr("tem FID mas não tem GC-MS F1"),
                tr("%1: tem FID mas não tem GC-MS F1").arg(names.value(oil)), true});
    m_runsValue->setText(tr("%1 / %2").arg(runs.size()).arg(integrated));
    m_operatorsValue->setText(QString::number(byOperator.size()));
    m_coverageValue->setText(tr("%1 / %2 / %3").arg(fid.size()).arg(f1.size()).arg(f2.size()));
    int needsCheck = 0;
    for (const LabAlert &a : m_alerts)
        needsCheck += a.needsCheck;
    m_alertsValue->setText(QString::number(needsCheck));
    m_alertsValue->setToolTip(tr("Alertas que pedem conferência (os \"Realinhado\" são só informativos: o tempo de "
                                 "retenção já foi corrigido pela série de n-alcanos)."));
    m_yearChart->setDistribution(tr("Injeções"), byYear, tr("Injeções"));
    m_operatorChart->setDistribution(tr("Operador"), topNWithOthers(byOperator, 8, tr("Outros")));
    // Filtro por categoria, com contagem; mantem a escolha anterior.
    QMap<QString, int> byCategory;
    for (const LabAlert &a : m_alerts)
        byCategory[a.category]++;
    const QString previous = m_alertFilter->currentData().toString();
    {
        const QSignalBlocker blocker(m_alertFilter);
        m_alertFilter->clear();
        m_alertFilter->addItem(tr("Todas as categorias (%1)").arg(m_alerts.size()), QString());
        for (auto it = byCategory.constBegin(); it != byCategory.constEnd(); ++it)
            m_alertFilter->addItem(QStringLiteral("%1 (%2)").arg(it.key()).arg(it.value()), it.key());
        m_alertFilter->setCurrentIndex(std::max(0, m_alertFilter->findData(previous)));
    }
    fillAlertTable();
}

void DashboardWidget::fillAlertTable()
{
    const QString category = m_alertFilter->currentData().toString();
    m_alertTable->setRowCount(0);
    for (const LabAlert &a : m_alerts) {
        if (!category.isEmpty() && a.category != category)
            continue;
        const int row = m_alertTable->rowCount();
        m_alertTable->insertRow(row);
        for (int col = 0; col < 3; ++col) {
            auto *item = new QTableWidgetItem(col == 0 ? a.sample : col == 1 ? a.category : a.detail);
            item->setToolTip(a.full);
            m_alertTable->setItem(row, col, item);
        }
    }
    if (m_alerts.isEmpty()) {
        m_alertTable->setRowCount(1);
        m_alertTable->setItem(0, 0, new QTableWidgetItem(tr("Nenhum alerta.")));
    }
}
