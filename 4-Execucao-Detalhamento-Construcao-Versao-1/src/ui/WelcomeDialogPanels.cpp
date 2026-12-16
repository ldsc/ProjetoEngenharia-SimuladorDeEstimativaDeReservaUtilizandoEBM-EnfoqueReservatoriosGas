// Paineis "Fontes de dados" / "Equipe e Orientacao" / "Apoio Institucional"
// da tela de boas-vindas. Ver WelcomeDialog.h para o motivo da divisao em
// arquivos.
#include "WelcomeDialog.h"

#include "ThemeManager.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QVBoxLayout>

namespace {
QLabel *makeBodyLabel(QWidget *parent, const QString &text)
{
    auto *label = new QLabel(text, parent);
    label->setWordWrap(true);
    // border: none explicito - QLabel e subclasse de QFrame no Qt, entao
    // herdaria a borda do QFrame { border: ...; } de
    // StyleManager::cardStyleSheet() aplicado no QFrame "card" pai
    // (makePanel(), WelcomeDialog.cpp) sem isso (Bloco 6, Planejamento.md
    // - complemento, mesma causa raiz do titulo de card).
    label->setStyleSheet(QStringLiteral("border: none;"));
    return label;
}
}

QFrame *WelcomeDialog::buildDataSourcesPanel()
{
    auto *frame = makePanel(tr("Fontes de dados"));
    auto *layout = qobject_cast<QVBoxLayout *>(frame->layout());

    layout->addWidget(makeBodyLabel(frame,
        tr("Amostras de campo — óleos coletados e caracterizados no laboratório.")));
    layout->addWidget(makeBodyLabel(frame,
        tr("Referências internacionais — 20 óleos de Peters et al. 2005, incluindo Bacia "
           "de Campos.")));

    return frame;
}

QWidget *WelcomeDialog::buildTeamPanel()
{
    // Equipe e Orientacao ficam em paineis separados (pedido explicito),
    // lado a lado num container so pra ocupar a largura melhor.
    auto *teamFrame = makePanel(tr("Equipe"));
    auto *teamLayout = qobject_cast<QVBoxLayout *>(teamFrame->layout());
    teamLayout->addWidget(makeBodyLabel(teamFrame, tr("Igor Benjamin de Souza (Aluno)")));
    teamLayout->addWidget(makeBodyLabel(teamFrame, tr("Damaris Machado de Araujo (Aluna)")));
    teamLayout->addWidget(makeBodyLabel(teamFrame, tr("Letícia Gomes Campo Claro (Aluna)")));

    auto *advisorsFrame = makePanel(tr("Orientação"));
    auto *advisorsLayout = qobject_cast<QVBoxLayout *>(advisorsFrame->layout());
    advisorsLayout->addWidget(
        makeBodyLabel(advisorsFrame, tr("Dr. Laércio Lopes Martins (Orientador)")));
    advisorsLayout->addWidget(makeBodyLabel(
        advisorsFrame, tr("Profª Drª Georgiana Feitosa da Cruz (Coorientadora)")));

    auto *container = new QWidget(this);
    auto *containerLayout = new QHBoxLayout(container);
    containerLayout->setContentsMargins(0, 0, 0, 0);
    containerLayout->setSpacing(ThemeManager::spacing());
    containerLayout->addWidget(teamFrame);
    containerLayout->addWidget(advisorsFrame);

    return container;
}

QFrame *WelcomeDialog::buildInstitutionalSupportPanel()
{
    auto *frame = makePanel(tr("Apoio institucional"));
    auto *layout = qobject_cast<QVBoxLayout *>(frame->layout());

    // Placeholder visual ate termos os logos oficiais - so a borda
    // tracejada, sem nenhuma imagem inventada (Planejamento.md, Fase 9).
    auto *circlesRow = new QHBoxLayout();
    circlesRow->setSpacing(ThemeManager::spacing());

    const QStringList institutions = {
        QStringLiteral("UENF"), QStringLiteral("LabGeo"), QStringLiteral("LENEP")};
    for (const QString &institution : institutions) {
        auto *column = new QVBoxLayout();

        auto *circle = new QLabel(frame);
        circle->setFixedSize(88, 88);
        circle->setAlignment(Qt::AlignCenter);
        circle->setStyleSheet(QStringLiteral(
            "border: 2px dashed %1; border-radius: 44px; background-color: transparent;")
            .arg(ThemeManager::border().name()));

        auto *nameLabel = new QLabel(institution, frame);
        nameLabel->setAlignment(Qt::AlignCenter);
        // Mesma causa raiz do titulo de card (ver makeBodyLabel acima) -
        // sem isso herdaria a borda do QFrame "card" pai.
        nameLabel->setStyleSheet(QStringLiteral("border: none;"));

        column->addWidget(circle, 0, Qt::AlignHCenter);
        column->addWidget(nameLabel, 0, Qt::AlignHCenter);
        circlesRow->addLayout(column);
    }

    layout->addLayout(circlesRow);

    return frame;
}
