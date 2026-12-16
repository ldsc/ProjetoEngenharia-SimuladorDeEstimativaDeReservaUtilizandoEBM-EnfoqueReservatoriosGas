// Geracao do dendrograma de MultivariateAnalysisWidget - separado de
// MultivariateAnalysisWidget.cpp/Pca.cpp so por tamanho de arquivo
// (convencoes do projeto), mesma classe (mesmo padrao de GeochemistryTableWidget*.cpp).
#include "MultivariateAnalysisWidget.h"

#include "DendrogramView.h"
#include "Oil.h"
#include "OilService.h"

#include <QComboBox>
#include <QLabel>
#include <QSpinBox>

void MultivariateAnalysisWidget::showDendrogramEmptyState(const QString &message)
{
    m_dendrogramStatusLabel->setText(message);
    m_dendrogramView->clear(message);
}

void MultivariateAnalysisWidget::onGenerateDendrogram()
{
    const QVector<int> oilIds = checkedOilIds();
    if (oilIds.size() < 4) {
        showDendrogramEmptyState(tr("Selecione ao menos 4 amostras (%1 selecionada(s) agora) - com "
            "menos o resultado seria degenerado, mesmo critério mínimo do fluxo de análise do "
            "laboratório.").arg(oilIds.size()));
        return;
    }

    const QVector<QString> ratios = checkedRatioFormulas();
    if (ratios.size() < 2) {
        showDendrogramEmptyState(tr("Selecione ao menos 2 razões em comum entre as amostras "
            "escolhidas (%1 selecionada(s) agora) - agrupamento hierárquico precisa de pelo menos "
            "2 variáveis.").arg(ratios.size()));
        return;
    }

    const int k = m_kSpin->value();
    if (k > oilIds.size()) {
        showDendrogramEmptyState(tr("K (%1) não pode ser maior que o número de amostras "
            "selecionadas (%2).").arg(k).arg(oilIds.size()));
        return;
    }

    const auto method = static_cast<HierarchicalClusterService::LinkageMethod>(
        m_linkageCombo->currentData().toInt());

    const auto result = m_clusterService->computeClusters(oilIds, ratios, method);
    if (!result) {
        showDendrogramEmptyState(m_clusterService->lastError());
        return;
    }

    const QVector<int> labels = HierarchicalClusterService::cutTree(*result, k);
    if (labels.isEmpty()) {
        showDendrogramEmptyState(tr("Não foi possível cortar a árvore em %1 clusters.").arg(k));
        return;
    }

    QVector<QString> leafNames;
    leafNames.reserve(result->oilIds.size());
    for (int oilId : result->oilIds) {
        const auto oil = m_oilService->getOilById(oilId);
        leafNames.append(oil ? oil->displayName() : tr("?"));
    }

    QVector<DendrogramView::Merge> merges;
    merges.reserve(result->merges.size());
    for (const ClusterMerge &merge : result->merges)
        merges.append(DendrogramView::Merge{ merge.left, merge.right, merge.height });

    // Altura de corte = ponto medio entre a ultima fusao aplicada (indice
    // n-k-1) e a proxima (indice n-k) - mesma contagem de
    // HierarchicalClusterService::cutTree() (aplica so as primeiras n-k
    // fusoes), so que aqui e' pra saber ONDE desenhar a linha pontilhada,
    // nao pra recalcular o corte em si.
    const int n = result->oilIds.size();
    const int mergesToApply = n - k;
    double cutHeight;
    if (mergesToApply <= 0) {
        cutHeight = result->merges.isEmpty() ? 1.0 : result->merges.first().height / 2.0;
    } else if (mergesToApply >= result->merges.size()) {
        cutHeight = result->merges.last().height * 1.05;
    } else {
        cutHeight = (result->merges.at(mergesToApply - 1).height + result->merges.at(mergesToApply).height) / 2.0;
    }

    m_dendrogramStatusLabel->setText(tr("%1 amostras, %2 razões usadas, %3 clusters (K=%4).")
        .arg(result->oilIds.size()).arg(result->usedRatios.size()).arg(k).arg(k));
    m_dendrogramView->setDendrogram(leafNames, merges, labels, cutHeight);
}
