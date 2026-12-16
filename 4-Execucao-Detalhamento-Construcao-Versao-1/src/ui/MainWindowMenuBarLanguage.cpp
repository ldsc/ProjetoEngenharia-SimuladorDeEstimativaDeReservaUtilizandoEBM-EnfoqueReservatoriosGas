// Submenu "Idioma" de MainWindow (Fase 11). Separado de
// MainWindowMenuBar.cpp so por tamanho de arquivo (convencoes do projeto: ~150 linhas)
// - mesmo padrao ja usado ali mesmo (comentario no topo daquele arquivo).
#include "MainWindow.h"

#include "DatabaseManager.h"
#include "LanguageManager.h"

#include <QAction>
#include <QActionGroup>
#include <QApplication>
#include <QMenu>
#include <QMessageBox>
#include <QProcess>
#include <QStandardPaths>

void MainWindow::setupLanguageMenu(QMenu *settingsMenu)
{
    // Um item marcavel por idioma de LanguageManager::availableLanguages(),
    // agrupados num QActionGroup exclusivo (mesmo padrao de radio button) -
    // adicionar Espanhol depois e so mais um item nessa lista
    // (LanguageManager.h), nada aqui muda.
    auto *languageMenu = settingsMenu->addMenu(tr("Idioma"));
    auto *languageGroup = new QActionGroup(this);
    languageGroup->setExclusive(true);
    const QString currentLanguage = LanguageManager::currentLanguageCode();
    for (const LanguageManager::Language &language : LanguageManager::availableLanguages()) {
        auto *languageAction = languageMenu->addAction(language.displayName);
        languageAction->setCheckable(true);
        languageAction->setChecked(language.code == currentLanguage);
        languageGroup->addAction(languageAction);
        const QString code = language.code;
        connect(languageAction, &QAction::triggered, this, [this, code] { switchLanguage(code); });
    }
}

void MainWindow::switchLanguage(const QString &code)
{
    if (code == LanguageManager::currentLanguageCode())
        return; // mesmo idioma ja selecionado, nada a fazer

    const auto reply = QMessageBox::question(this, tr("Idioma"),
        tr("O programa precisa reiniciar para aplicar o novo idioma. Reiniciar agora?"),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::Yes);
    if (reply != QMessageBox::Yes)
        return;

    LanguageManager::setCurrentLanguageCode(code);

    // Mesmo desenho de "Abrir Perfil" (ManageProfilesDialog::onOpen()):
    // nova instancia via QProcess::startDetached, nao troca "ao vivo".
    // Diferenca: ali a janela atual continua aberta (documento novo, tipo
    // Inkscape); aqui a instancia atual FECHA logo depois (mesma janela
    // reaberta no idioma novo) - por isso preserva o --database do perfil
    // atualmente aberto, se nao for o padrao (senao a instancia nova
    // abriria o banco padrao, trocando de banco sem o usuario pedir).
    QStringList args;
    const QString currentDbPath = DatabaseManager::instance().getDatabase().databaseName();
    const QString defaultDbPath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
        + QStringLiteral("/bdlgqf.db");
    if (!currentDbPath.isEmpty() && currentDbPath != defaultDbPath)
        args << QStringLiteral("--database") << currentDbPath;

    if (!QProcess::startDetached(QCoreApplication::applicationFilePath(), args)) {
        QMessageBox::warning(this, tr("Idioma"),
            tr("Não foi possível reiniciar o programa automaticamente. Reinicie manualmente para "
               "aplicar o novo idioma."));
        return;
    }

    qApp->quit();
}
