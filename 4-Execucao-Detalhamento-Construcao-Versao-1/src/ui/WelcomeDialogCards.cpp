// Grid de cards da tela de boas-vindas - um por aba da MainWindow. Ver
// WelcomeDialog.h para o motivo da divisao em arquivos.
#include "WelcomeDialog.h"

#include "StyleManager.h"
#include "ThemeManager.h"

#include <QFrame>
#include <QGridLayout>
#include <QLabel>
#include <QVBoxLayout>
#include <QVector>

namespace {
struct CardInfo {
    QString name;
    QString description;
};
}

QWidget *WelcomeDialog::buildCardsGrid()
{
    // Ordem de exibicao aqui e so didatica (agrupa Perfil geoquimico/Mapa/
    // Relatorios por afinidade de fluxo de trabalho) - nao precisa bater
    // com a ordem das abas em MainWindow::setupUi().
    const QVector<CardInfo> cards = {
        {tr("Biblioteca"),
            tr("Consulte e filtre as amostras de óleo cadastradas no banco.")},
        {tr("Comparar"),
            tr("Compare duas ou mais amostras lado a lado; com duas, também o índice de "
               "similaridade.")},
        {tr("Estatísticas"),
            tr("Média, desvio padrão e distribuição do conjunto de amostras.")},
        {tr("Classificação"),
            tr("Classificação manual por grau API, com sugestão de categoria.")},
        {tr("Perfil geoquímico"),
            tr("Compostos, biomarcadores e razões diagnósticas por amostra; correlação "
               "entre amostras por desvio padrão relativo.")},
        {tr("Mapa"),
            tr("Visualização geográfica da origem das amostras cadastradas.")},
        {tr("Relatórios"),
            tr("Exportação em CSV, JSON e PDF, incluindo relatórios de comparação e "
               "estatísticos.")},
        {tr("Análise Multivariada"),
            tr("PCA e dendrograma das amostras pelas razões em comum.")},
        {tr("Gráficos"),
            tr("Figuras do artigo por grupo de amostras (radares, PCA, diagramas de "
               "origem e maturidade), exportáveis em PNG, SVG e PDF.")},
        {tr("Cromatogramas"),
            tr("Grade de cromatogramas por grupo e íon, com os picos integrados, e "
               "fotos das amostras.")},
    };

    auto *grid = new QWidget(this);
    auto *gridLayout = new QGridLayout(grid);
    gridLayout->setSpacing(ThemeManager::spacing());

    const int columns = 2;
    for (int i = 0; i < cards.size(); ++i) {
        const CardInfo &card = cards.at(i);

        auto *cardFrame = new QFrame(grid);
        cardFrame->setStyleSheet(StyleManager::cardStyleSheet());
        StyleManager::applyCardShadow(cardFrame);

        auto *cardLayout = new QVBoxLayout(cardFrame);
        cardLayout->setContentsMargins(12, 10, 12, 10);
        cardLayout->setSpacing(4);

        // border: none explicito nos dois labels abaixo (Bloco 6,
        // Planejamento.md - complemento) - QLabel e subclasse de QFrame no
        // Qt, entao a regra "QFrame { border: ...; border-radius: ...px; }"
        // de StyleManager::cardStyleSheet() (aplicada em cardFrame acima)
        // tambem casa com qualquer QLabel filho sem override proprio de
        // "border" - cada um vira uma caixa com borda redundante com a do
        // card por fora. Confirmado rodando o programa de verdade (nao so
        // captura automatizada).
        auto *nameLabel = new QLabel(card.name, cardFrame);
        nameLabel->setStyleSheet(QStringLiteral("font-weight: 600; border: none;"));
        auto *descriptionLabel = new QLabel(card.description, cardFrame);
        descriptionLabel->setWordWrap(true);
        descriptionLabel->setStyleSheet(
            QStringLiteral("color: %1; border: none;").arg(ThemeManager::textSecondary().name()));

        cardLayout->addWidget(nameLabel);
        cardLayout->addWidget(descriptionLabel);

        gridLayout->addWidget(cardFrame, i / columns, i % columns);
    }

    return grid;
}
