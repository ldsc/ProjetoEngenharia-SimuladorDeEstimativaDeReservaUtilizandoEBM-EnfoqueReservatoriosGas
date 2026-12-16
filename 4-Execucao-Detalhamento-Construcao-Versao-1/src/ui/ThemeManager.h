#ifndef THEMEMANAGER_H
#define THEMEMANAGER_H

#include <QColor>
#include <QString>

// Paleta de cores e medidas de layout (espacamento, raio de canto) usadas
// pela interface.
//
// Alternancia claro/escuro (Fase 9, menu Configuracoes -> "Tema escuro"):
// estado em memoria via isDarkMode()/setDarkMode(), nao persistido entre
// execucoes (o pedido da Fase 9 so cobre persistir a preferencia da tela
// de boas-vindas via QSettings, nao a do tema - reavaliar se um dia for
// pedido). StyleManager/ThemeManager nao vem de codigo anterior: a
// versao anterior do projeto que os citava foi abandonada; esta e uma
// implementacao nova.
class ThemeManager
{
public:
    static bool isDarkMode();
    static void setDarkMode(bool enabled);

    static QColor background();
    static QColor surface();
    static QColor accent();
    static QColor textPrimary();
    static QColor textSecondary();
    static QColor border();

    // Cor por tipo de amostra (Oil::type() - "Natural" ou "Derramado"),
    // usada nos pontos do mapa (StaticMapView). Nao existia distincao de
    // cor por tipo em nenhum outro lugar do codigo ainda - decisao nova,
    // tomada aqui (verde pra Natural, laranja pra Derramado - mesma
    // familia "Apple system colors" do accent() ja em uso). Tipo
    // desconhecido/vazio cai em textSecondary(), neutro.
    static QColor colorForOilType(const QString &type);

    // Escala de espacamento (Bloco 6, Planejamento.md - "Sistema de
    // tokens central") - 4 degraus fixos (8/12/16/24px) em vez de valores
    // soltos espalhados pelos widgets. spacing() e o degrau "padrao" (SM,
    // 12px) e ja era usado assim antes desta escala existir - mantido com
    // o nome antigo pra nao obrigar uma renomeacao em todo o codigo que ja
    // chama ThemeManager::spacing().
    static int spacingXS();  // 8px  - folga apertada (ex.: padding de item de lista)
    static int spacing();    // 12px - espacamento padrao entre campos/linhas
    static int spacingMD();  // 16px - margem padrao de pagina/dialogo
    static int spacingLG();  // 24px - separacao entre secoes/blocos maiores
    static int cornerRadius();

    // Sombra sutil pra cards/tabela (QGraphicsDropShadowEffect via
    // StyleManager::applyCardShadow) - leve, diferente do
    // QGraphicsBlurEffect, que continua de fora por ser mais pesado
    // (Planejamento.md secao 5).
    static QColor shadowColor();
    static int shadowBlurRadius();
    static int shadowOffsetY();
};

#endif // THEMEMANAGER_H
