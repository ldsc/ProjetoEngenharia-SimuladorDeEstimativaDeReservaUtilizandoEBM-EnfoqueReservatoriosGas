#include "FirstRunDialog.h"

#include "StyleManager.h"
#include "ThemeManager.h"

#include <QCheckBox>
#include <QFileDialog>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

FirstRunDialog::FirstRunDialog(QWidget *parent)
    : QDialog(parent)
    , m_dontAskAgainCheck(nullptr)
{
    // Sem MainWindow como parent (mostrado antes dela existir, main.cpp) -
    // diferente de WelcomeDialog/ManageProfilesDialog, que herdam o
    // stylesheet via cascata de widget-filho. Aplicado direto aqui, mesma
    // chamada que MainWindow faz sobre si mesma, pra nao destoar visualmente
    // logo na primeira tela que o usuario ve.
    setWindowTitle(tr("Bem-vindo(a) ao GeoForense"));
    setStyleSheet(StyleManager::styleSheet());
    setMinimumWidth(480);
    setupUi();
}

void FirstRunDialog::setupUi()
{
    const int spacing = ThemeManager::spacing();
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(spacing, spacing, spacing, spacing);
    layout->setSpacing(spacing);

    auto *titleLabel = new QLabel(tr("Qual banco de dados você quer usar?"), this);
    titleLabel->setStyleSheet(QStringLiteral("font-size: 16px; font-weight: 600;"));
    layout->addWidget(titleLabel);

    auto *descriptionLabel = new QLabel(
        tr("Primeira vez executando o programa nesta máquina. Crie um banco novo, abra um "
           "banco .db existente (de outro computador ou backup), ou continue com o banco "
           "padrão vazio - o que você escolher aqui passa a abrir automaticamente da próxima "
           "vez (mudável a qualquer momento em Arquivo > Novo/Abrir banco de dados)."),
        this);
    descriptionLabel->setWordWrap(true);
    layout->addWidget(descriptionLabel);

    auto *createButton = new QPushButton(tr("Criar Banco Novo..."), this);
    connect(createButton, &QPushButton::clicked, this, &FirstRunDialog::onCreateNew);
    layout->addWidget(createButton);

    auto *openButton = new QPushButton(tr("Abrir Banco Existente..."), this);
    connect(openButton, &QPushButton::clicked, this, &FirstRunDialog::onOpenExisting);
    layout->addWidget(openButton);

    auto *defaultButton = new QPushButton(tr("Usar Banco Padrão (vazio)"), this);
    connect(defaultButton, &QPushButton::clicked, this, &FirstRunDialog::onUseDefault);
    layout->addWidget(defaultButton);

    layout->addSpacing(spacing);
    m_dontAskAgainCheck = new QCheckBox(tr("Não perguntar novamente"), this);
    layout->addWidget(m_dontAskAgainCheck);
}

bool FirstRunDialog::dontAskAgainChecked() const
{
    return m_dontAskAgainCheck && m_dontAskAgainCheck->isChecked();
}

void FirstRunDialog::onCreateNew()
{
    // Mesmo filtro/extensao de MainWindow::onNewDatabase() (MainWindowMenuBar.cpp).
    QString path = QFileDialog::getSaveFileName(this, tr("Novo Banco de Dados"),
        QString(), tr("Banco de dados (*.db)"));
    if (path.isEmpty())
        return;
    if (!path.endsWith(QStringLiteral(".db"), Qt::CaseInsensitive))
        path += QStringLiteral(".db");
    m_chosenPath = path;
    accept();
}

void FirstRunDialog::onOpenExisting()
{
    // Mesmo filtro de MainWindow::onOpenDatabase() (MainWindowMenuBar.cpp).
    const QString path = QFileDialog::getOpenFileName(this, tr("Abrir Banco de Dados"),
        QString(), tr("Banco de dados (*.db)"));
    if (path.isEmpty())
        return;
    m_chosenPath = path;
    accept();
}

void FirstRunDialog::onUseDefault()
{
    m_chosenPath.clear();
    accept();
}
