// Botao "Correlacionar com outras amostras" (auditoria da monografia
// contra o codigo: CorrelationService existia desde a Fase 5 mas nunca
// tinha sido ligado a nenhuma tela) de GeochemistryTableWidget. Separado
// de GeochemistryTableWidget.cpp/Paste.cpp/Save.cpp/Ratio.cpp so por
// tamanho de arquivo (convencoes do projeto) - mesma classe, so a metade "abre
// CorrelationDialog pra amostra selecionada" isolada do resto.
#include "CorrelationDialog.h"
#include "GeochemistryTableWidget.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

void GeochemistryTableWidget::setupCorrelationSection(QHBoxLayout *row)
{
    auto *correlateButton = new QPushButton(tr("Correlacionar com outras amostras"), this);
    connect(correlateButton, &QPushButton::clicked, this, &GeochemistryTableWidget::onCorrelateClicked);
    row->addWidget(correlateButton);
}

void GeochemistryTableWidget::onCorrelateClicked()
{
    const int oilId = currentOilId();
    if (oilId < 0) {
        m_statusLabel->setText(tr("Selecione uma amostra."));
        return;
    }

    CorrelationDialog dialog(m_oilService, m_geochemistryService, m_correlationService, oilId, this);
    dialog.exec();
}
