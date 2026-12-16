#include "WelcomeDialog.h"

#include "StyleManager.h"
#include "ThemeManager.h"

#include <QCheckBox>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QPixmap>
#include <QPushButton>
#include <QScrollArea>
#include <QSettings>
#include <QSvgRenderer>
#include <QVBoxLayout>

namespace {
// Mesmo contrato de MainWindow::kShowWelcomeKey (MainWindow.h/.cpp) - so
// escrita aqui (checkbox "Nao mostrar novamente"); a leitura que decide se
// o dialogo aparece e responsabilidade de MainWindow::maybeShowWelcomeDialog().
const QString kShowWelcomeKey = QStringLiteral("ui/showWelcomeOnStartup");

// Selo em tamanho de cabecalho de dialogo - mesma tecnica de main.cpp
// (loadSplashPixmap: QSvgRenderer direto, sem depender do plugin de icone
// SVG), so que num tamanho bem menor. Mantem a proporcao do viewBox
// (680x440) pra nao distorcer.
QPixmap renderSeloPixmap(int height)
{
    QSvgRenderer renderer(QStringLiteral(":/selo.svg"));
    const QSize nativeSize = (renderer.isValid() && !renderer.defaultSize().isEmpty())
        ? renderer.defaultSize()
        : QSize(680, 440);
    const int width = height * nativeSize.width() / nativeSize.height();

    QPixmap pixmap(width, height);
    pixmap.fill(Qt::transparent);
    if (renderer.isValid()) {
        QPainter painter(&pixmap);
        renderer.render(&painter);
    }
    return pixmap;
}
}

WelcomeDialog::WelcomeDialog(QWidget *parent)
    : QDialog(parent)
    , m_dontShowAgainCheck(nullptr)
{
    setWindowTitle(tr("Bem-vindo(a)"));
    setStyleSheet(StyleManager::styleSheet());
    resize(760, 660);
    setupUi();

    connect(this, &QDialog::finished, this, &WelcomeDialog::onFinished);
}

void WelcomeDialog::setupUi()
{
    const int spacing = ThemeManager::spacing();

    auto *outerLayout = new QVBoxLayout(this);

    auto *scrollArea = new QScrollArea(this);
    scrollArea->setWidgetResizable(true);
    scrollArea->setFrameShape(QFrame::NoFrame);

    auto *content = new QWidget(scrollArea);
    auto *contentLayout = new QVBoxLayout(content);
    contentLayout->setContentsMargins(spacing, spacing, spacing, spacing);
    contentLayout->setSpacing(spacing);

    // Cabecalho: selo + titulo + subtitulo.
    auto *headerRow = new QHBoxLayout();
    auto *seloLabel = new QLabel(content);
    seloLabel->setPixmap(renderSeloPixmap(72));
    headerRow->addWidget(seloLabel);

    auto *titleColumn = new QVBoxLayout();
    auto *titleLabel = new QLabel(tr("GeoForense"), content);
    titleLabel->setStyleSheet(QStringLiteral("font-size: 22px; font-weight: 700;"));
    auto *subtitleLabel = new QLabel(
        tr("Forensic Petroleum Geochemistry — Laboratório de Geoquímica Forense, LENEP/UENF"),
        content);
    subtitleLabel->setStyleSheet(
        QStringLiteral("color: %1;").arg(ThemeManager::textSecondary().name()));
    subtitleLabel->setWordWrap(true);
    titleColumn->addWidget(titleLabel);
    titleColumn->addWidget(subtitleLabel);
    headerRow->addLayout(titleColumn, 1);
    contentLayout->addLayout(headerRow);

    auto *descriptionLabel = new QLabel(
        tr("Sistema para gerenciamento, comparação e correlação de amostras de óleo, com "
           "perfil geoquímico e visualização geográfica de origem."),
        content);
    descriptionLabel->setWordWrap(true);
    contentLayout->addWidget(descriptionLabel);

    // Atalhos: fecham o dialogo e pedem pra MainWindow trocar de aba.
    auto *shortcutsRow = new QHBoxLayout();
    auto *libraryButton = new QPushButton(tr("Ir para Biblioteca"), content);
    connect(libraryButton, &QPushButton::clicked, this, [this] {
        emit openLibraryRequested();
        accept();
    });
    auto *comparisonButton = new QPushButton(tr("Comparar óleos"), content);
    connect(comparisonButton, &QPushButton::clicked, this, [this] {
        emit openComparisonRequested();
        accept();
    });
    shortcutsRow->addWidget(libraryButton);
    shortcutsRow->addWidget(comparisonButton);
    shortcutsRow->addStretch();
    contentLayout->addLayout(shortcutsRow);

    contentLayout->addWidget(buildCardsGrid());
    contentLayout->addWidget(buildDataSourcesPanel());
    contentLayout->addWidget(buildTeamPanel());
    contentLayout->addWidget(buildInstitutionalSupportPanel());
    contentLayout->addStretch();

    scrollArea->setWidget(content);
    outerLayout->addWidget(scrollArea);

    // Rodape fora da area de rolagem - sempre visivel.
    auto *footerRow = new QHBoxLayout();
    m_dontShowAgainCheck = new QCheckBox(tr("Não mostrar novamente"), this);
    footerRow->addWidget(m_dontShowAgainCheck);
    footerRow->addStretch();
    auto *startButton = new QPushButton(tr("Começar"), this);
    connect(startButton, &QPushButton::clicked, this, &QDialog::accept);
    footerRow->addWidget(startButton);
    outerLayout->addLayout(footerRow);
}

void WelcomeDialog::onFinished()
{
    // Roda ao fechar por qualquer caminho (atalho, Comecar, X da janela,
    // Esc) - so grava se o usuario realmente marcou a caixa.
    if (!m_dontShowAgainCheck->isChecked())
        return;

    QSettings settings;
    settings.setValue(kShowWelcomeKey, false);
}

QFrame *WelcomeDialog::makePanel(const QString &title)
{
    auto *frame = new QFrame(this);
    frame->setStyleSheet(StyleManager::cardStyleSheet());
    StyleManager::applyCardShadow(frame);

    auto *layout = new QVBoxLayout(frame);
    layout->setContentsMargins(ThemeManager::spacing(), ThemeManager::spacing(),
        ThemeManager::spacing(), ThemeManager::spacing());
    layout->addWidget(makeSectionTitle(title));

    return frame;
}

QLabel *WelcomeDialog::makeSectionTitle(const QString &text)
{
    auto *label = new QLabel(text);
    label->setStyleSheet(QStringLiteral("font-size: 15px; font-weight: 600; border: none;"));
    return label;
}
