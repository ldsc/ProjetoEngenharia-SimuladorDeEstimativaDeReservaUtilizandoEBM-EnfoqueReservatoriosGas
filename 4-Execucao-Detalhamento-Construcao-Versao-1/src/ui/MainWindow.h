#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QString>

#include <memory>

class ChromatogramRunRepository;
class ClassificationRepository;
class OriginSearchService;
class ProfileIntegrationService;
class SampleGroupRepository;
class SampleGroupService;
class ClassificationService;
class ComparisonService;
class CorrelationService;
class ExportService;
class GeochemistryRepository;
class GeochemistryService;
class HierarchicalClusterService;
class OilRepository;
class OilService;
class PcaService;
class StatisticsService;
class QLabel;
class QListWidget;
class QMenu;
class QTabWidget;

// Janela principal do BDLGQF.
//
// Fase 2: QTabWidget com a aba "Biblioteca" funcional, provando que
// Interface -> Service -> Repository -> Banco fecha o ciclo
// (Planejamento.md). Fase 3: abas "Comparar", "Estatisticas" e
// "Classificacao". Fase 4: aba "Relatorios". Fase 5: aba "Perfil
// Geoquimico". Fase 6: aba "Mapa" (MapWidget escolhe StaticMapView ou
// WebMapView em tempo de execucao - ver MapWidget.h). Fase 9: menu bar
// (Arquivo/Ferramentas/Configuracoes/Ajuda - ver MainWindowMenuBar.cpp).
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

    // Le QSettings (kShowWelcomeKey) e, se true, exibe WelcomeDialog de
    // forma modal - chamado por main.cpp antes de window.show(), pra
    // garantir que o dialogo (quando existe) e o primeiro a ganhar foco,
    // nao a janela principal. Ver WelcomeDialog.h.
    void maybeShowWelcomeDialog();

private slots:
    // Ver MainWindowMenuBar.cpp - implementacao dos itens do menu,
    // separada so por tamanho de arquivo (convencoes do projeto: ~150 linhas).
    void onNewDatabase();
    void onOpenDatabase();
    void onManageProfiles();
    void onMergeDatabase();
    void onToggleDarkTheme(bool checked);
    void onToggleWelcomeOnStartup(bool checked);
    void onAbout();
    void onImportChromatograms();
    void onOriginSearch();
    void onSuggestTypes();
    void onReviewTypeDisagreements();  // MainWindowTypeReview.cpp

private:
    void suggestOutroTypes();  // MainWindowTools.cpp
    void setupUi();
    void setupMenuBar();
    // Barra de ferramentas, painel de modos e barra de status (MainWindowChrome.cpp).
    void setupChrome();
    void updateStatusBar();

    // Submenu "Idioma" de setupMenuBar() - implementacao em
    // MainWindowMenuBarLanguage.cpp (junto de switchLanguage() logo
    // abaixo), separada so por tamanho de arquivo (mesmo motivo que ja
    // tirou switchDatabase() etc. de MainWindow.cpp pra
    // MainWindowMenuBar.cpp, convencoes do projeto: ~150 linhas).
    void setupLanguageMenu(QMenu *settingsMenu);

    // Fecha a conexao atual, abre path como o novo banco, persiste path
    // via DatabaseManager::setLastUsedPath() (senao uma proxima abertura
    // simples do programa voltaria pro banco padrao, nao pro que acabou
    // de ser escolhido - bug real, corrigido junto com esta troca pra
    // "ao vivo") e chama refreshAllTabs(). Historico: a 1a versao so
    // trocava a conexao e mandava reiniciar o programa pra ver os dados
    // novos - a troca de conexao entao ja funcionava (repositorios pegam
    // DatabaseManager::instance().getDatabase() na hora de cada consulta,
    // nunca guardam a conexao), so faltava recarregar o cache de
    // OilService e repopular as abas, que e o que refreshAllTabs() faz
    // agora (MainWindowRefresh.cpp).
    void switchDatabase(const QString &path);

    // Recarrega o cache de OilService UMA vez e chama refresh() em cada aba
    // que tiver - as abas so leem o cache ja recarregado, nao recarregam por
    // conta propria (achado C5) - ver MainWindowRefresh.cpp. Itera
    // por indice + qobject_cast em vez de guardar um ponteiro tipado por
    // aba, pra nao duplicar a lista de abas em dois lugares (aqui e
    // setupUi()). Dois disparadores: switchDatabase()/onMergeDatabase()
    // (MainWindowMenuBar.cpp) chamam direto apos trocar a conexao; e
    // OilService::oilsChanged() (setupUi(), conectado direto aqui) chama a
    // qualquer addOil/updateOil/deleteOil bem-sucedido, em qualquer aba -
    // sem isso, uma amostra cadastrada na Biblioteca so aparecia no combo
    // de Comparar/Classificacao/Perfil Geoquimico/Relatorios/Analise
    // Multivariada (as 5 abas sem botao "Atualizar") depois de reiniciar o
    // programa - bug real, achado rodando com banco grande (58+ amostras).
    void refreshAllTabs();

    // Grava a nova preferencia de idioma (QSettings, via LanguageManager)
    // e relanca uma instancia nova via QProcess::startDetached, encerrando
    // esta em seguida - mesmo racional de switchDatabase() (mais simples
    // reiniciar que re-traduzir 7 abas ja construidas), so que aqui a
    // instancia atual FECHA depois (janela reaberta no mesmo lugar, nao
    // uma janela adicional como em ManageProfilesDialog::onOpen()).
    // Preserva o --database do perfil atualmente aberto, se nao for o
    // padrao (ver MainWindowMenuBar.cpp). Chamado por lambda a partir de
    // setupMenuBar() - nao e slot porque o codigo do idioma varia por
    // item de menu, precisa ser capturado.
    void switchLanguage(const QString &code);

    // Indices das abas que a tela de boas-vindas sabe pular direto pra
    // (Biblioteca/Comparar) - os outros botoes da tela nao trocam de aba,
    // entao nao precisam de constante aqui. Tem que bater com a ordem de
    // m_tabs->addTab() em setupUi() (Dashboard e a 1a aba desde a Fase 9).
    enum TabIndex {
        TabIndexDashboard = 0,
        TabIndexLibrary = 1,
        TabIndexComparison = 2,
    };

    // Chave QSettings compartilhada pelo item de menu "Mostrar tela de
    // boas-vindas ao iniciar" (MainWindowMenuBar.cpp) e por
    // maybeShowWelcomeDialog() - uma unica definicao pras dias metades
    // desta classe (MainWindow.cpp/MainWindowMenuBar.cpp). WelcomeDialog
    // guarda a propria copia do literal so pra escrever a mesma chave
    // (checkbox "Nao mostrar novamente") sem precisar incluir MainWindow.h.
    static const QString kShowWelcomeKey;

    // Nenhuma dessas classes e QObject - o ciclo de vida e gerenciado aqui
    // via unique_ptr, nao pelo mecanismo de parentesco do Qt.
    std::unique_ptr<OilRepository> m_repository;
    std::unique_ptr<OilService> m_oilService;
    std::unique_ptr<ComparisonService> m_comparisonService;
    std::unique_ptr<StatisticsService> m_statisticsService;
    std::unique_ptr<ClassificationRepository> m_classificationRepository;
    std::unique_ptr<ClassificationService> m_classificationService;
    std::unique_ptr<ExportService> m_exportService;
    std::unique_ptr<GeochemistryRepository> m_geochemistryRepository;
    std::unique_ptr<GeochemistryService> m_geochemistryService;
    std::unique_ptr<CorrelationService> m_correlationService;
    std::unique_ptr<PcaService> m_pcaService;
    std::unique_ptr<HierarchicalClusterService> m_clusterService;
    // Importacao em lote de cromatogramas, grupos e fotos (schema v5).
    std::unique_ptr<ChromatogramRunRepository> m_runRepository;
    std::unique_ptr<ProfileIntegrationService> m_integrationService;
    std::unique_ptr<OriginSearchService> m_originSearchService;
    std::unique_ptr<SampleGroupRepository> m_groupRepository;
    std::unique_ptr<SampleGroupService> m_groupService;
    QTabWidget *m_tabs;
    QListWidget *m_modes = nullptr;
    QLabel *m_statusDb = nullptr;
    QLabel *m_statusCount = nullptr;
};

#endif // MAINWINDOW_H
