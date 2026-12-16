#ifndef STYLEMANAGER_H
#define STYLEMANAGER_H

#include <QString>

class QChart;
class QWidget;

// Gera a folha de estilo (QSS) da aplicacao a partir das cores e medidas do
// ThemeManager.
//
// Versao minima da Fase 2: cores, cantos arredondados, espacamento, sombra
// sutil em cards/tabela. QGraphicsBlurEffect fica de fora ainda - e mais
// pesado que o drop shadow, Planejamento.md secao 5 trata ele (so o blur)
// como polimento opcional, primeiro a cortar se pesar na performance.
class StyleManager
{
public:
    static QString styleSheet();

    // QSS de um card generico (superficie/borda/raio do ThemeManager) -
    // usado em todo QFrame que deve parecer um "card" (OilCardWidget,
    // paineis/cards de WelcomeDialog, cards de resumo de DashboardWidget).
    // Centralizado aqui pra nao repetir a mesma string em cada widget -
    // combinar sempre com applyCardShadow() no mesmo QFrame.
    //
    // objectName vazio (padrao) gera "QFrame { ... }", que tambem pega todo
    // QFrame filho (QLabel, QComboBox, editores de texto sao QFrame) - quem
    // usa assim zera a borda dos filhos a mao (DashboardWidget). Informando
    // objectName, a regra vira "QFrame#objectName { ... }" e vale so para o
    // proprio card (ClassificationWidget).
    static QString cardStyleSheet(const QString &objectName = QString());

    // Sombra via QGraphicsDropShadowEffect - nao da pra fazer isso por QSS
    // (Qt Widgets nao tem "box-shadow"). Usar em cards/superficies que
    // devem parecer "flutuar" sobre o fundo (por ora, a tabela da
    // Biblioteca; estende pros cards quando o grid estilizado existir).
    static void applyCardShadow(QWidget *target);

    // Aplica as cores do ThemeManager (fundo, texto, grade) a um QChart -
    // Qt Charts nao herda a QSS da aplicacao (desenha em QGraphicsScene, nao
    // em widgets), entao cada QChart precisa disso explicitamente. Usado
    // por StatisticsWidget (DistributionChartView) e ComparisonWidget.
    static void applyChartTheme(QChart *chart);
};

#endif // STYLEMANAGER_H
