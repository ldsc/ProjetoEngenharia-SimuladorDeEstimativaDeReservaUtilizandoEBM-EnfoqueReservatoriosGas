#include "ThemeManager.h"

namespace {
bool g_darkMode = false;
}

bool ThemeManager::isDarkMode() { return g_darkMode; }
void ThemeManager::setDarkMode(bool enabled) { g_darkMode = enabled; }

QColor ThemeManager::background()
{
    return g_darkMode ? QColor(0x1C, 0x1C, 0x1E) : QColor(0xF5, 0xF5, 0xF7);
}

QColor ThemeManager::surface()
{
    return g_darkMode ? QColor(0x2C, 0x2C, 0x2E) : QColor(0xFF, 0xFF, 0xFF);
}

QColor ThemeManager::accent()
{
    // Azul "system blue" da Apple - variante um pouco mais clara no
    // escuro (0A84FF), como no HIG deles, pra manter contraste.
    return g_darkMode ? QColor(0x0A, 0x84, 0xFF) : QColor(0x00, 0x71, 0xE3);
}

QColor ThemeManager::textPrimary()
{
    return g_darkMode ? QColor(0xF5, 0xF5, 0xF7) : QColor(0x1D, 0x1D, 0x1F);
}

QColor ThemeManager::textSecondary()
{
    return g_darkMode ? QColor(0x98, 0x98, 0x9D) : QColor(0x6E, 0x6E, 0x73);
}

QColor ThemeManager::border()
{
    return g_darkMode ? QColor(0x3A, 0x3A, 0x3C) : QColor(0xD2, 0xD2, 0xD7);
}

QColor ThemeManager::colorForOilType(const QString &type)
{
    if (type == QStringLiteral("Óleo cru"))
        return QColor(0x34, 0xC7, 0x59); // Apple system green
    if (type == QStringLiteral("Derramado"))
        return QColor(0xFF, 0x95, 0x00); // Apple system orange
    // Tipos do schema v5 (importacao em lote): combustivel/derivado,
    // extrato de rocha geradora e outro.
    if (type == QStringLiteral("Combustível"))
        return QColor(0xFF, 0x3B, 0x30); // Apple system red
    if (type == QStringLiteral("Rocha geradora"))
        return QColor(0xA2, 0x84, 0x5E); // Apple system brown
    if (type == QStringLiteral("Desemulsificante"))
        return QColor(0xAF, 0x52, 0xDE); // Apple system purple
    if (type == QStringLiteral("Outro"))
        return QColor(0x8E, 0x8E, 0x93); // Apple system gray
    return textSecondary();
}

int ThemeManager::spacingXS() { return 8; }
int ThemeManager::spacing() { return 12; }
int ThemeManager::spacingMD() { return 16; }
int ThemeManager::spacingLG() { return 24; }
int ThemeManager::cornerRadius() { return 10; }

// Preto com alpha baixo (~12%) - sombra sutil, nao um efeito pesado.
// Mesmo valor nos dois temas - continua sutil no escuro tambem.
QColor ThemeManager::shadowColor() { return QColor(0, 0, 0, 30); }
int ThemeManager::shadowBlurRadius() { return 18; }
int ThemeManager::shadowOffsetY() { return 2; }
