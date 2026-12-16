// Menu bar de MainWindow (Fase 9). Separado de MainWindow.cpp so por
// tamanho de arquivo (convencoes do projeto: ~150 linhas) - mesma classe, so a
// metade "menus" isolada da metade "abas" (mesmo padrao de
// ExportServicePdf.cpp/OilRepositoryMapping.cpp).
#include <QDialog>
#include <QDialogButtonBox>
#include <QFile>
#include <QTextBrowser>
#include <QVBoxLayout>
#include "MainWindow.h"

#include "ImportChromatogramsDialog.h"

#include "DatabaseManager.h"
#include "ManageProfilesDialog.h"
#include "MergeDatabaseDialog.h"
#include "StyleManager.h"
#include "ThemeManager.h"

#include <QAction>
#include <QApplication>
#include <QFileDialog>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QSettings>

void MainWindow::setupMenuBar()
{
    auto *fileMenu = menuBar()->addMenu(tr("&Arquivo"));
    fileMenu->addAction(tr("Novo banco de dados..."), this, &MainWindow::onNewDatabase);
    fileMenu->addAction(tr("Abrir banco de dados..."), this, &MainWindow::onOpenDatabase);
    fileMenu->addSeparator();
    fileMenu->addAction(tr("Gerenciar Bancos/Perfis..."), this, &MainWindow::onManageProfiles);
    fileMenu->addSeparator();
    fileMenu->addAction(tr("Mesclar Banco Externo..."), this, &MainWindow::onMergeDatabase);
    fileMenu->addAction(tr("Importar pasta de cromatogramas..."), this, &MainWindow::onImportChromatograms);
    fileMenu->addSeparator();
    fileMenu->addAction(tr("Sair"), qApp, &QApplication::quit);

    // Ferramentas (out/2026): busca de origem - ver MainWindowTools.cpp. A
    // biblioteca de referencia do Biomarker Guide entra sozinha ao abrir o
    // banco (MainWindow::MainWindow).
    auto *toolsMenu = menuBar()->addMenu(tr("&Ferramentas"));
    toolsMenu->addAction(tr("Buscar similaridade e origem..."), this, &MainWindow::onOriginSearch);
    toolsMenu->addAction(tr("Sugerir tipo das amostras \"Outro\"..."), this, &MainWindow::onSuggestTypes);
    toolsMenu->addAction(tr("Revisar tipos que discordam das amostras parecidas..."), this,
        &MainWindow::onReviewTypeDisagreements);

    auto *settingsMenu = menuBar()->addMenu(tr("&Configurações"));

    auto *darkThemeAction = settingsMenu->addAction(tr("Tema escuro"));
    darkThemeAction->setCheckable(true);
    darkThemeAction->setChecked(ThemeManager::isDarkMode());
    connect(darkThemeAction, &QAction::toggled, this, &MainWindow::onToggleDarkTheme);

    settingsMenu->addSeparator();

    const QSettings settings;
    auto *welcomeAction = settingsMenu->addAction(tr("Mostrar tela de boas-vindas ao iniciar"));
    welcomeAction->setCheckable(true);
    welcomeAction->setChecked(settings.value(kShowWelcomeKey, true).toBool());
    connect(welcomeAction, &QAction::toggled, this, &MainWindow::onToggleWelcomeOnStartup);

    settingsMenu->addSeparator();

    // Submenu "Idioma" - ver MainWindowMenuBarLanguage.cpp.
    setupLanguageMenu(settingsMenu);

    auto *helpMenu = menuBar()->addMenu(tr("&Ajuda"));
    helpMenu->addAction(tr("Sobre o GeoForense..."), this, &MainWindow::onAbout);
    helpMenu->addAction(tr("Licenças de terceiros..."), this, [this] {
        QFile file(QStringLiteral(":/avisos-de-terceiros.md"));
        if (!file.open(QIODevice::ReadOnly))
            return;
        QDialog dialog(this);
        dialog.setWindowTitle(tr("Licenças de terceiros"));
        dialog.resize(700, 500);
        auto *text = new QTextBrowser(&dialog);
        text->setMarkdown(QString::fromUtf8(file.readAll()));
        auto *buttons = new QDialogButtonBox(QDialogButtonBox::Close, &dialog);
        connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
        auto *layout = new QVBoxLayout(&dialog);
        layout->addWidget(text);
        layout->addWidget(buttons);
        dialog.exec();
    });
    helpMenu->addAction(tr("Sobre o Qt..."), qApp, &QApplication::aboutQt);
}

void MainWindow::onNewDatabase()
{
    QString path = QFileDialog::getSaveFileName(this, tr("Novo Banco de Dados"),
        QString(), tr("Banco de dados (*.db)"));
    if (path.isEmpty())
        return;
    if (!path.endsWith(QStringLiteral(".db"), Qt::CaseInsensitive))
        path += QStringLiteral(".db");
    switchDatabase(path);
}

void MainWindow::onOpenDatabase()
{
    const QString path = QFileDialog::getOpenFileName(this, tr("Abrir Banco de Dados"),
        QString(), tr("Banco de dados (*.db)"));
    if (path.isEmpty())
        return;
    switchDatabase(path);
}

void MainWindow::onManageProfiles()
{
    ManageProfilesDialog dialog(this);
    dialog.exec();
}

void MainWindow::onMergeDatabase()
{
    MergeDatabaseDialog dialog(this);
    // So Accepted depois de uma mesclagem bem sucedida (ver
    // MergeDatabaseDialog::onMergeSelected()) - os oleos novos entram
    // direto no banco via SQL (MergeService), sem passar por
    // OilService::addOil(), entao o cache so reflete depois de um
    // refresh() explicito. refreshAllTabs() (nao so a Biblioteca) porque
    // os oleos mesclados tambem contam pro Dashboard/Comparar/
    // Estatisticas/Mapa etc., mesmo raciocinio de switchDatabase().
    if (dialog.exec() == QDialog::Accepted)
        refreshAllTabs();
}

void MainWindow::switchDatabase(const QString &path)
{
    // Troca a conexao e recarrega tudo ao vivo (refreshAllTabs(),
    // MainWindowRefresh.cpp) - nao precisa mais reiniciar o programa. Os
    // repositorios ja pegavam DatabaseManager::instance().getDatabase()
    // na hora de cada consulta (nunca guardavam a conexao antiga), entao
    // so faltava alguem recarregar o cache de OilService e repopular as
    // abas depois da troca.
    DatabaseManager::instance().close();

    if (DatabaseManager::instance().initialize(path)) {
        // Persiste o caminho pra uma proxima abertura simples do programa
        // (sem --database) continuar neste banco, nao voltar pro padrao.
        DatabaseManager::setLastUsedPath(path);
        refreshAllTabs();
        QMessageBox::information(this, tr("Banco de Dados"), tr("Banco alterado."));
    } else {
        QMessageBox::critical(this, tr("Banco de Dados"),
            tr("Não foi possível abrir o banco em:\n%1").arg(path));
    }
}

void MainWindow::onToggleDarkTheme(bool checked)
{
    ThemeManager::setDarkMode(checked);
    setStyleSheet(StyleManager::styleSheet());
}

void MainWindow::onToggleWelcomeOnStartup(bool checked)
{
    QSettings settings;
    settings.setValue(kShowWelcomeKey, checked);
}

void MainWindow::onAbout()
{
    QMessageBox::about(this, tr("Sobre o GeoForense"),
        tr("<h3>GeoForense</h3>"
           "<p>Versão 1.0</p>"
           "<p><b>Equipe:</b><br>"
           "Igor Benjamin de Souza<br>"
           "Damaris Machado de Araujo<br>"
           "Leticia Gomes Campo Claro</p>"
           "<p><b>Orientação:</b><br>"
           "Dr. Laércio Lopes Martins (Orientador)<br>"
           "Profª Drª Georgiana Feitosa da Cruz (Coorientadora)</p>"));
}

void MainWindow::onImportChromatograms()
{
    // A gravacao emite OilService::oilsChanged() no fim
    // (ProfileIntegrationService::persist) - refreshAllTabs() ja roda por
    // ai; os grupos/injecoes novos tambem aparecem nas abas que os leem.
    ImportChromatogramsDialog dialog(m_integrationService.get(), this);
    dialog.exec();
    refreshAllTabs();
}
