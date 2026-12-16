// Selecao de amostras/razoes + calculo do PCA de MultivariateAnalysisWidget
// - separado de MultivariateAnalysisWidget.cpp so por tamanho de arquivo
// (convencoes do projeto), mesma classe (mesmo padrao de GeochemistryTableWidget*.cpp).
#include "MultivariateAnalysisWidget.h"
#include "MultivariateMatrixBuilder.h"

#include "Oil.h"
#include "OilService.h"
#include "PcaScatterChartView.h"
#include "PcaService.h"

#include <QLabel>
#include <QListWidget>
#include <QListWidgetItem>
#include <QSignalBlocker>

#include <algorithm>

void MultivariateAnalysisWidget::refresh()
{
    populateOilsList();
    refreshRatiosList();
    showPcaEmptyState(tr("Selecione amostras e clique em Calcular PCA."));
    showDendrogramEmptyState(tr("Selecione amostras e clique em Gerar Dendrograma."));
}

void MultivariateAnalysisWidget::populateOilsList()
{
    // clear() so passou a ser necessario com refresh() acima - antes,
    // populateOilsList() so era chamado uma vez (construtor), nunca de
    // novo sobre uma lista ja preenchida.
    m_oilsList->clear();
    QVector<std::shared_ptr<Oil>> oils = m_oilService->getAllOils();
    std::sort(oils.begin(), oils.end(), [](const auto &a, const auto &b) {
        return a->displayName().localeAwareCompare(b->displayName()) < 0;
    });

    for (const auto &oil : oils) {
        auto *item = new QListWidgetItem(oil->displayName(), m_oilsList);
        item->setFlags(Qt::ItemIsUserCheckable | Qt::ItemIsEnabled | Qt::ItemIsSelectable);
        item->setCheckState(Qt::Unchecked);
        item->setData(Qt::UserRole, oil->id());
    }
}

QVector<int> MultivariateAnalysisWidget::checkedOilIds() const
{
    QVector<int> ids;
    for (int row = 0; row < m_oilsList->count(); ++row) {
        QListWidgetItem *item = m_oilsList->item(row);
        if (item->checkState() == Qt::Checked)
            ids.append(item->data(Qt::UserRole).toInt());
    }
    return ids;
}

QVector<QString> MultivariateAnalysisWidget::checkedRatioFormulas() const
{
    QVector<QString> formulas;
    for (int row = 0; row < m_ratiosList->count(); ++row) {
        QListWidgetItem *item = m_ratiosList->item(row);
        if (item->checkState() == Qt::Checked)
            formulas.append(item->text());
    }
    return formulas;
}

void MultivariateAnalysisWidget::onSelectAllOils()
{
    // QSignalBlocker em vez de deixar itemChanged disparar (e chamar
    // refreshRatiosList()) uma vez por linha - com 31+ amostras isso
    // recalcularia a interseccao repetidas vezes a toa; um refresh so no
    // final basta.
    {
        const QSignalBlocker blocker(m_oilsList);
        for (int row = 0; row < m_oilsList->count(); ++row)
            if (!m_oilsList->item(row)->isHidden())  // so as visiveis na busca
                m_oilsList->item(row)->setCheckState(Qt::Checked);
    }
    refreshRatiosList();
}

void MultivariateAnalysisWidget::onClearOilsSelection()
{
    {
        const QSignalBlocker blocker(m_oilsList);
        for (int row = 0; row < m_oilsList->count(); ++row)
            m_oilsList->item(row)->setCheckState(Qt::Unchecked);
    }
    refreshRatiosList();
}

void MultivariateAnalysisWidget::onOilsSelectionChanged()
{
    refreshRatiosList();
}

void MultivariateAnalysisWidget::refreshRatiosList()
{
    const QVector<int> oilIds = checkedOilIds();
    const QVector<QString> common = m_pcaService->commonRatios(oilIds);

    // Qualquer desmarcacao manual anterior nao atravessa um recalculo da
    // interseccao - reinicia tudo marcado (estado "usa tudo que da" por
    // padrao, mais simples de entender que tentar preservar selecao
    // parcial contra um conjunto de razoes que acabou de mudar).
    m_ratiosList->clear();
    for (const QString &formula : common) {
        auto *item = new QListWidgetItem(formula, m_ratiosList);
        item->setFlags(Qt::ItemIsUserCheckable | Qt::ItemIsEnabled | Qt::ItemIsSelectable);
        item->setCheckState(Qt::Checked);
    }
}

void MultivariateAnalysisWidget::showPcaEmptyState(const QString &message)
{
    m_pcaStatusLabel->setText(message);
    m_varianceLabel->clear();
    m_chartView->clearChart(message);
}

void MultivariateAnalysisWidget::onCalculatePca()
{
    const QVector<int> oilIds = checkedOilIds();
    if (oilIds.size() < 4) {
        showPcaEmptyState(tr("Selecione ao menos 4 amostras (%1 selecionada(s) agora) - com menos "
            "o resultado seria degenerado, mesmo critério mínimo do fluxo de análise do "
            "laboratório.").arg(oilIds.size()));
        return;
    }

    const QVector<QString> ratios = checkedRatioFormulas();
    if (ratios.size() < 2) {
        showPcaEmptyState(tr("Selecione ao menos 2 razões em comum entre as amostras escolhidas "
            "(%1 selecionada(s) agora) - PCA precisa de pelo menos 2 variáveis.").arg(ratios.size()));
        return;
    }

    const auto result = m_pcaService->computePca(oilIds, ratios);
    if (!result) {
        showPcaEmptyState(m_pcaService->lastError());
        return;
    }

    QVector<PcaScatterChartView::Point> points;
    points.reserve(result->oilIds.size());
    for (int i = 0; i < result->oilIds.size(); ++i) {
        const auto oil = m_oilService->getOilById(result->oilIds.at(i));
        if (!oil || result->scores.at(i).size() < 2)
            continue;
        PcaScatterChartView::Point point;
        point.name = oil->displayName();
        point.colorGroup = oil->type();
        point.pc1 = result->scores.at(i).at(0);
        point.pc2 = result->scores.at(i).at(1);
        points.append(point);
    }

    const double pc1Variance = result->explainedVarianceRatio.at(0) * 100.0;
    const double pc2Variance = result->explainedVarianceRatio.at(1) * 100.0;

    // Aviso informativo, NAO bloqueante - amostras <= razoes selecionadas
    // limita o numero de componentes principais uteis ao menor dos dois
    // (numComponents = min(n-1, p) em PcaService::computePca(); com
    // amostras <= razoes, quem limita e' n-1, nao p). Nao impede o
    // calculo - PC1/PC2 continuam validos e sao exibidos normalmente,
    // so avisa que componentes mais adiante (PC3 em diante) tendem a
    // ficar pouco confiaveis/inexistentes.
    if (oilIds.size() <= ratios.size()) {
        m_pcaStatusLabel->setText(tr("Aviso: %1 amostra(s) selecionada(s) para %2 razão/razões - o "
            "número de componentes principais úteis fica limitado ao menor entre os dois. PC1/PC2 "
            "continuam válidos, mas considere selecionar mais amostras para um resultado mais robusto.")
            .arg(oilIds.size()).arg(ratios.size()));
    } else {
        m_pcaStatusLabel->clear();
    }

    m_varianceLabel->setText(tr("PC1: %1% | PC2: %2%  (%3 amostras, %4 razões usadas, %5 células preenchidas com a média)")
        .arg(QString::number(pc1Variance, 'f', 1), QString::number(pc2Variance, 'f', 1))
        .arg(result->oilIds.size())
        .arg(result->usedRatios.size())
        .arg(MultivariateMatrixBuilder::lastImputedCells()));
    m_chartView->setPoints(points,
        tr("PC1 (%1%)").arg(QString::number(pc1Variance, 'f', 1)),
        tr("PC2 (%1%)").arg(QString::number(pc2Variance, 'f', 1)));
}
