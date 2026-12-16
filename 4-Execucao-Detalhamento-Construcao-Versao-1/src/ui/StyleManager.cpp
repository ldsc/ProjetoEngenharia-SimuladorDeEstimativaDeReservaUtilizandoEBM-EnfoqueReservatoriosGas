#include "StyleManager.h"
#include "ThemeManager.h"

#include <QAbstractAxis>
#include <QBrush>
#include <QChart>
#include <QFont>
#include <QGraphicsDropShadowEffect>
#include <QLegend>
#include <QPen>
#include <QPieSeries>
#include <QWidget>

QString StyleManager::styleSheet()
{
    const int radius = ThemeManager::cornerRadius();
    const int spacing = ThemeManager::spacing();

    return QStringLiteral(
        "QWidget { background-color: %1; color: %4; font-size: 13px; }"
        "QMainWindow { background-color: %1; }"
        "QTabWidget::pane { border: none; background-color: %2; top: -1px; }"
        "QTabBar::tab { background-color: transparent; color: %5; padding: %8px %9px; "
        "    margin-right: 4px; border-top-left-radius: %7px; border-top-right-radius: %7px; }"
        "QTabBar::tab:selected { background-color: %2; color: %4; font-weight: 600; }"
        // gridline-color so importa quando setShowGrid(true) - as tabelas
        // (Perfil Geoquimico, Correlacao etc.) agora desligam a grade de
        // celula e usam listras alternadas (setAlternatingRowColors, cada
        // instancia) no lugar; alternate-background-color e' respeitado
        // pelo QSS no nivel do widget (diferente da borda por item, ver
        // QListWidget::item:selected acima - aquela regra nao renderiza,
        // essa aqui sim, confirmado rodando o programa de verdade).
        "QTableWidget { background-color: %2; border: 1px solid %6; border-radius: %7px; "
        "    gridline-color: %6; alternate-background-color: %1; }"
        "QHeaderView::section { background-color: %2; color: %5; border: none; "
        "    border-bottom: 1px solid %6; padding: %8px; }"
        "QPushButton { background-color: %3; color: white; border: none; border-radius: %7px; "
        "    padding: %8px %9px; }"
        "QPushButton:hover { background-color: %3; }"
        // QListWidget (ex.: lista de biomarcadores do CorrelationDialog)
        // nao tinha NENHUMA regra propria antes - sem separador entre
        // itens, uma selecao de varios itens consecutivos (uso normal:
        // marcar 4-5 biomarcadores pro radar) vira um bloco solido sem
        // fronteira visivel entre um item e o proximo, mesmo o item
        // individual estando corretamente selecionado (confirmado
        // rodando o programa de verdade - nao era regra de QSS
        // vazando, so falta de qualquer separador).
        "QListWidget { background-color: %2; border: 1px solid %6; border-radius: %7px; }"
        "QListWidget::item { padding: %8px %9px; border-bottom: 1px solid %6; }"
        // O separador cinza (%6) some contra o azul do item selecionado
        // (baixo contraste, confirmado rodando o programa de verdade -
        // o primeiro teste com so a regra acima ainda parecia um bloco
        // solido pra uma selecao de varios itens seguidos) - precisa de
        // um separador PROPRIO pro estado selecionado, com contraste
        // contra o azul (branco translucido).
        "QListWidget::item:selected { background-color: %3; color: white; "
        "    border-bottom: 1px solid rgba(255, 255, 255, 70); }"
        "QLabel { background-color: transparent; }"
        // Moldura estilo software de engenharia: barra de ferramentas e
        // status planas, painel de modos a direita, cantos retos e densos.
        "QToolBar { background-color: %2; border: none; border-bottom: 1px solid %6; spacing: 2px; padding: 2px; }"
        "QToolButton { background-color: transparent; color: %4; border: 1px solid transparent; "
        "    padding: 3px 8px; font-size: 12px; }"
        "QToolButton:hover { background-color: %1; border: 1px solid %6; }"
        "QStatusBar { background-color: %2; color: %5; border-top: 1px solid %6; font-size: 12px; }"
        "QStatusBar::item { border: none; }"
        "QMenuBar { background-color: %2; border-bottom: 1px solid %6; }"
        "QDockWidget { color: %5; font-weight: 600; titlebar-close-icon: none; }"
        "QDockWidget::title { background-color: %1; border-bottom: 1px solid %6; padding: 6px 10px; text-align: left; }"
        "QListWidget#modesList { background-color: %2; border: none; border-left: 1px solid %6; "
        "    border-radius: 0px; outline: 0; }"
        "QListWidget#modesList::item { padding: 5px 12px; border-bottom: none; }"
        "QListWidget#modesList::item:disabled { color: %5; background-color: %1; font-size: 11px; "
        "    font-weight: 700; padding: 6px 10px; margin-top: 4px; }"
        "QListWidget#modesList::item:selected { background-color: %3; color: white; }"
        "QListWidget#modesList::item:hover:!selected:!disabled { background-color: %1; }")
        .arg(ThemeManager::background().name(),
             ThemeManager::surface().name(),
             ThemeManager::accent().name(),
             ThemeManager::textPrimary().name(),
             ThemeManager::textSecondary().name(),
             ThemeManager::border().name())
        .arg(radius)
        .arg(spacing / 2)
        .arg(spacing);
}

QString StyleManager::cardStyleSheet(const QString &objectName)
{
    const QString selector = objectName.isEmpty()
        ? QStringLiteral("QFrame")
        : QStringLiteral("QFrame#") + objectName;
    return QStringLiteral(
        "%1 { background-color: %2; border: 1px solid %3; border-radius: %4px; }")
        .arg(selector, ThemeManager::surface().name(), ThemeManager::border().name())
        .arg(ThemeManager::cornerRadius());
}

void StyleManager::applyCardShadow(QWidget *target)
{
    if (!target)
        return;

    // O effect e "adotado" pelo widget (parent = target) - Qt cuida do
    // ciclo de vida dele junto com o widget.
    auto *shadow = new QGraphicsDropShadowEffect(target);
    shadow->setColor(ThemeManager::shadowColor());
    shadow->setBlurRadius(ThemeManager::shadowBlurRadius());
    shadow->setOffset(0, ThemeManager::shadowOffsetY());
    target->setGraphicsEffect(shadow);
}

void StyleManager::applyChartTheme(QChart *chart)
{
    if (!chart)
        return;

    // Qt Charts desenha numa QGraphicsScene, nao herda a QSS da aplicacao
    // (StyleManager::styleSheet()) como o resto da interface - por isso
    // cada cor precisa ser setada aqui manualmente. Chamar depois de
    // anexar os eixos ao chart (chart->axes() so tem conteudo nesse
    // ponto).
    chart->setBackgroundBrush(QBrush(ThemeManager::surface()));
    chart->setBackgroundPen(QPen(ThemeManager::border()));
    chart->setTitleBrush(QBrush(ThemeManager::textPrimary()));

    // Fontes em pixel, na escala do "font-size: 14px" da QSS: sem isto o
    // chart usa a fonte do sistema (bem maior em algumas telas) e titulo,
    // legenda e rotulos espremiam a area do grafico (rotulos de eixo
    // pulados ou trocados por "...").
    auto pixelFont = [](int px, bool bold = false) {
        QFont font;
        font.setPixelSize(px);
        font.setBold(bold);
        return font;
    };
    chart->setTitleFont(pixelFont(15, true));

    if (chart->legend()) {
        chart->legend()->setLabelColor(ThemeManager::textPrimary());
        chart->legend()->setFont(pixelFont(13));
    }

    for (QAbstractSeries *series : chart->series()) {
        if (auto *pie = qobject_cast<QPieSeries *>(series)) {
            for (QPieSlice *slice : pie->slices())
                slice->setLabelFont(pixelFont(13));
        }
    }

    for (QAbstractAxis *axis : chart->axes()) {
        axis->setLabelsFont(pixelFont(13));
        axis->setTitleFont(pixelFont(13));
        axis->setLabelsColor(ThemeManager::textSecondary());
        axis->setTitleBrush(QBrush(ThemeManager::textSecondary()));
        axis->setLinePen(QPen(ThemeManager::border()));
        axis->setGridLineColor(ThemeManager::border());
    }
}
