#ifndef LANGUAGEMANAGER_H
#define LANGUAGEMANAGER_H

#include <QString>
#include <QVector>

class QApplication;

// Idioma da interface (Fase 11, menu Configurações -> submenu "Idioma").
// Persistido via QSettings (mesma convenção de chave "ui/..." de
// MainWindow::kShowWelcomeKey) e aplicado por reinicialização completa do
// processo (MainWindow::switchLanguage(), em MainWindowMenuBar.cpp), não
// troca "ao vivo" - mesmo racional já registrado pra troca de banco
// (MainWindow::switchDatabase()): mais simples e seguro reiniciar do que
// re-traduzir 7 abas e diálogos já construídos.
//
// Como ThemeManager/StyleManager, esta classe fica fora de
// uml/classes.puml de propósito - o arquivo documenta explicitamente que
// só cobre domínio/persistência/negócio, com uma única exceção pontual já
// registrada (MapView, Fase 6). Um helper de UI como este não se qualifica
// pra outra exceção.
//
// availableLanguages() é o ÚNICO lugar que precisa mudar pra adicionar um
// novo idioma (Espanhol - Planejamento.md, Fase 11, próximo passo depois
// desta classe): um Language{} novo na lista, com o código e o .qm gerado
// por lupdate/lrelease (CMakeLists.txt) - nenhuma outra lógica deste
// arquivo, main.cpp ou MainWindowMenuBar.cpp precisa saber quantos idiomas
// existem.
class LanguageManager
{
public:
    struct Language
    {
        QString code;        // "pt_BR", "en_US" - chave persistida em QSettings
        QString qmResource;  // recurso Qt do .qm (":/i18n/BDLGQF_en_US.qm");
                              // vazio para o idioma de origem (pt_BR), que
                              // não precisa de QTranslator nenhum
        QString displayName; // nome mostrado no menu, no próprio idioma
                              // (convenção universal de seletor de idioma -
                              // "English" não vira "Inglês" mesmo com a UI
                              // em português)
    };

    // pt_BR primeiro (idioma de origem = padrão). Função comum, não uma
    // tabela global const - chamada em runtime, depois do QApplication já
    // existir (main.cpp/setupMenuBar()), então usar QCoreApplication::
    // translate() aqui dentro é seguro. O const global de
    // ComparisonWidget.cpp (kDifferenceLabels, Fase 11 Padrão 2) mostrou o
    // problema oposto: escopo de arquivo roda na inicialização estática,
    // antes do QApplication/QTranslator existirem, e tr()/
    // QCoreApplication::translate() ali sempre devolve o texto de origem.
    static QVector<Language> availableLanguages();

    // Código do idioma persistido (QSettings, chave "ui/language") ou
    // "pt_BR" se nunca foi trocado.
    static QString currentLanguageCode();

    // Grava o novo código em QSettings - não aplica nada sozinho (quem
    // troca de idioma precisa reiniciar o processo pra pegar a tradução
    // nova, ver comentário da classe).
    static void setCurrentLanguageCode(const QString &code);

    // Instala o QTranslator do idioma persistido em app - chamado por
    // main.cpp logo após o QApplication existir e antes de qualquer janela
    // ser construída (senão strings já usadas pelo splash/
    // QCommandLineParser ficariam presas no idioma de origem). Também
    // instala o qtbase_<idioma>.qm do próprio Qt (botões padrão de
    // diálogo), inclusive em pt_BR. O .qm do programa não é instalado
    // se o idioma atual for o de origem (pt_BR) ou se o .qm não
    // existir/falhar ao carregar (fallback silencioso pro texto original,
    // mesmo comportamento padrão do Qt quando QTranslator::load() falha).
    static void installTranslator(QApplication &app);
};

#endif // LANGUAGEMANAGER_H
