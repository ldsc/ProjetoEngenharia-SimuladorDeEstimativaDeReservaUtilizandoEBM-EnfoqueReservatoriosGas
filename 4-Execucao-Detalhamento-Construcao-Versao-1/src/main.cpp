#include <QApplication>
#include <QCommandLineOption>
#include <QCommandLineParser>
#include <QDebug>
#include <QDir>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QFileInfo>
#include <QPainter>
#include <QPixmap>
#include <QSplashScreen>
#include <QStandardPaths>
#include <QSvgRenderer>
#include <QTimer>

#include "data/DatabaseManager.h"
#include "ui/FirstRunDialog.h"
#include "ui/LanguageManager.h"
#include "ui/MainWindow.h"

namespace {
// Renderiza o selo (embutido via ui/resources/resources.qrc) num QPixmap
// pro splash - tamanho nativo do SVG (viewBox 680x440, ver defaultSize())
// pra nao distorcer, sobre um quadro branco com margem (fundo
// transparente deixava a logo ilegivel contra o papel de parede).
QPixmap loadSplashPixmap()
{
    constexpr int kMargin = 32;
    QSvgRenderer renderer(QStringLiteral(":/selo.svg"));
    const QSize logoSize = (renderer.isValid() && !renderer.defaultSize().isEmpty())
        ? renderer.defaultSize()
        : QSize(680, 440);

    QPixmap pixmap(logoSize + QSize(2 * kMargin, 2 * kMargin));
    pixmap.fill(Qt::white);
    QPainter painter(&pixmap);
    painter.setPen(QColor(200, 200, 200));
    painter.drawRect(pixmap.rect().adjusted(0, 0, -1, -1));
    if (renderer.isValid())
        renderer.render(&painter, QRectF(QPointF(kMargin, kMargin), logoSize));
    return pixmap;
}
}

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    // Nunca declarado antes (achado colateral numa sessao de trabalho,
    // ago/2026) - sem isso QSettings() cai num organizationName vazio,
    // gravando as preferencias reais (idioma, tema, banco padrao,
    // "nao perguntar novamente" etc.) em "~/.config/Unknown Organization/
    // BDLGQF.conf" - funcional, mas nome de pasta pouco profissional pra
    // um programa que sai da maquina de desenvolvimento. applicationName
    // ja "acertava sozinho" antes disso (Qt deriva do nome do executavel,
    // BDLGQF, quando nao setado) - so organizationName precisava mesmo do
    // set explicito; os dois abaixo por clareza e pra nao depender do
    // nome do binario continuar sendo exatamente esse.
    QApplication::setOrganizationName(QStringLiteral("LENEP-UENF"));
    QApplication::setApplicationName(QStringLiteral("BDLGQF"));
    // Liga a janela ao atalho geoforense.desktop (icone na barra do
    // GNOME/KDE, inclusive no Wayland).
    QGuiApplication::setDesktopFileName(QStringLiteral("geoforense"));

    // Fase 11 - le a preferencia de idioma (QSettings) e instala o
    // QTranslator correspondente ANTES de qualquer string ser traduzida
    // (parser abaixo, splash, MainWindow) - trocar de idioma so tem efeito
    // completo se acontecer aqui, logo apos o QApplication existir e antes
    // de qualquer janela ser construida (ver LanguageManager.h/
    // MainWindow::switchLanguage() em MainWindowMenuBarLanguage.cpp, que
    // reinicia o processo pra garantir isso, em vez de tentar re-traduzir
    // widgets ja construidos).
    LanguageManager::installTranslator(app);

    // --database <caminho>: abre um arquivo de banco especifico em vez do
    // padrao - base pra Fase 7 (perfis de banco). Desenho decidido: cada
    // perfil abre numa janela/processo novo e independente (tipo
    // Inkscape), nao uma troca "ao vivo" dentro da mesma janela - por
    // isso o suporte entra aqui, no processo novo via linha de comando,
    // nao como uma acao dentro de uma janela ja aberta. So o suporte de
    // linha de comando por enquanto - gerenciador de perfis e tela de
    // selecao ainda nao existem (Planejamento.md, Fase 7).
    QCommandLineParser parser;
    parser.setApplicationDescription(
        QObject::tr("GeoForense - Forensic Petroleum Geochemistry (LENEP/UENF)"));
    parser.addHelpOption();
    const QCommandLineOption databaseOption(QStringLiteral("database"),
        QObject::tr("Abre um arquivo de banco de dados especifico em vez do padrao."),
        QObject::tr("caminho"));
    parser.addOption(databaseOption);
    parser.process(app);

    // Local do .db: o caminho passado via --database, se informado; senao
    // o ultimo banco aberto explicitamente pelo usuario (DatabaseManager::
    // lastUsedPath(), Arquivo > Abrir/Novo banco de dados... ou Gerenciar
    // Perfis > Abrir), se ainda existir no disco; senao FirstRunDialog
    // decide (estilo Inkscape: criar/abrir/usar padrao), a menos que
    // DatabaseManager::skipFirstRunDialog() esteja marcado. Exportar/
    // Importar (Fase 7) sao copias explicitas para/de um caminho escolhido
    // pelo usuario - nao mudam onde o banco padrao vive; --database e
    // independente disso, so escolhe qual arquivo ESTE processo abre.
    //
    // FirstRunDialog roda ANTES do splash (proposital) - splash e "aguarde
    // carregando", nao cabe atras de um dialogo interativo esperando
    // decisao do usuario; o splash so faz sentido depois que dbPath ja
    // esta decidido, cobrindo a inicializacao de verdade (banco + MainWindow).
    QString dbPath;
    if (parser.isSet(databaseOption)) {
        dbPath = parser.value(databaseOption);
        QDir().mkpath(QFileInfo(dbPath).absolutePath());
    } else {
        const QString lastUsed = DatabaseManager::lastUsedPath();
        if (!lastUsed.isEmpty() && QFileInfo::exists(lastUsed)) {
            dbPath = lastUsed;
        } else {
            if (!DatabaseManager::skipFirstRunDialog()) {
                FirstRunDialog firstRunDialog;
                firstRunDialog.exec();
                if (firstRunDialog.dontAskAgainChecked())
                    DatabaseManager::setSkipFirstRunDialog(true);
                dbPath = firstRunDialog.chosenPath();
            }

            if (dbPath.isEmpty()) {
                const QString dataDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
                QDir().mkpath(dataDir);
                dbPath = dataDir + QStringLiteral("/bdlgqf.db");
            } else {
                QDir().mkpath(QFileInfo(dbPath).absolutePath());
            }

            // Qualquer resolucao aqui (escolhida no dialogo ou o padrao) vira
            // "o banco que sempre abre" da proxima vez - e o que o usuario
            // pediu ("definir um principal"), e junto ja evita reentrar nesta
            // ramificacao (lastUsed deixa de estar vazio) mesmo sem marcar
            // "Nao perguntar novamente".
            DatabaseManager::setLastUsedPath(dbPath);
        }
    }

    // Splash antes da inicializacao de verdade (banco, MainWindow) - fecha
    // sozinha assim que a janela principal estiver pronta (splash.finish()
    // la embaixo), mas fica no minimo kSplashMinMs na tela pra logo ser
    // vista mesmo quando a inicializacao e rapida.
    constexpr qint64 kSplashMinMs = 3000;
    QSplashScreen splash(loadSplashPixmap());
    splash.showMessage(QObject::tr("Carregando..."), Qt::AlignBottom | Qt::AlignHCenter, Qt::black);
    splash.show();
    app.processEvents();
    QElapsedTimer splashTimer;
    splashTimer.start();

    if (!DatabaseManager::instance().initialize(dbPath)) {
        qCritical() << "Falha ao inicializar o banco de dados em" << dbPath
                     << "-" << DatabaseManager::instance().lastError();
        return 1;
    }

    MainWindow window;

    // Completa o tempo minimo do splash (event loop rodando, splash repinta).
    if (const qint64 remaining = kSplashMinMs - splashTimer.elapsed(); remaining > 0) {
        QEventLoop wait;
        QTimer::singleShot(remaining, &wait, &QEventLoop::quit);
        wait.exec();
    }

    // Antes de window.show(): se a tela de boas-vindas aparecer, ela e o
    // primeiro widget visivel (e o primeiro a ganhar foco), nao a janela
    // principal ainda escondida (ver MainWindow::maybeShowWelcomeDialog()).
    window.maybeShowWelcomeDialog();

    window.show();
    splash.finish(&window);

    return app.exec();
}
