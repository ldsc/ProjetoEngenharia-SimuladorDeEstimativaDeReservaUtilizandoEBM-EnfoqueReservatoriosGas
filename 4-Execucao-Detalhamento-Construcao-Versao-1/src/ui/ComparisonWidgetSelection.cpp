// Lista de amostras com checkbox de ComparisonWidget (populate/checked/
// selecionar todos/limpar) - separado de ComparisonWidget.cpp so por
// tamanho de arquivo (convencoes do projeto), mesma classe. Mesmo padrao ja usado em
// MultivariateAnalysisWidgetPca.cpp pras mesmas 4 responsabilidades.
#include "ComparisonWidget.h"

#include "Oil.h"
#include "OilService.h"

#include <QListWidget>
#include <QListWidgetItem>

#include <algorithm>

void ComparisonWidget::populateOilsList()
{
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

QVector<int> ComparisonWidget::checkedOilIds() const
{
    QVector<int> ids;
    for (int row = 0; row < m_oilsList->count(); ++row) {
        QListWidgetItem *item = m_oilsList->item(row);
        if (item->checkState() == Qt::Checked)
            ids.append(item->data(Qt::UserRole).toInt());
    }
    return ids;
}

void ComparisonWidget::onSelectAllOils()
{
    for (int row = 0; row < m_oilsList->count(); ++row)
        if (!m_oilsList->item(row)->isHidden())  // so as visiveis na busca
            m_oilsList->item(row)->setCheckState(Qt::Checked);
}

void ComparisonWidget::onClearOilsSelection()
{
    for (int row = 0; row < m_oilsList->count(); ++row)
        m_oilsList->item(row)->setCheckState(Qt::Unchecked);
}
