#ifndef WELCOMEDIALOG_H
#define WELCOMEDIALOG_H

#include <QDialog>

class QCheckBox;
class QFrame;
class QLabel;

// Tela de boas-vindas (Fase 9, QDialog) - MainWindow::maybeShowWelcomeDialog()
// decide se ela aparece (QSettings ui/showWelcomeOnStartup, chave declarada
// em MainWindow::kShowWelcomeKey) e chama exec() antes da janela principal
// ganhar foco. Reativavel a qualquer momento no menu Configuracoes (ver
// MainWindowMenuBar.cpp).
//
// Os botoes de atalho (Ir para Biblioteca / Comparar oleos) nao conhecem
// QTabWidget diretamente - so emitem sinal. MainWindow conecta os sinais
// antes de exec() e troca a aba de la (unico dono do QTabWidget).
//
// "Nao mostrar novamente": grava false na mesma chave em onFinished(), que
// roda ao fechar por qualquer botao (atalho, Comecar ou X da janela).
//
// Conteudo dividido em 3 arquivos so por tamanho (convencoes do projeto ~150 linhas
// por arquivo, mesmo padrao de GeochemistryTableWidget):
// - WelcomeDialog.cpp: cabecalho (selo/titulo/subtitulo), descricao,
//   atalhos, checkbox + botao Comecar, onFinished().
// - WelcomeDialogCards.cpp: grid com 1 card por aba.
// - WelcomeDialogPanels.cpp: paineis Fontes de Dados / Equipe e
//   Orientacao / Apoio Institucional.
//
// Sem diagrama formal - uml/classes.puml so cobre dominio/persistencia/
// negocio, nao a camada de interface.
class WelcomeDialog : public QDialog
{
    Q_OBJECT

public:
    explicit WelcomeDialog(QWidget *parent = nullptr);

signals:
    void openLibraryRequested();
    void openComparisonRequested();

private slots:
    void onFinished();

private:
    void setupUi();
    QFrame *makePanel(const QString &title);
    static QLabel *makeSectionTitle(const QString &text);

    QWidget *buildCardsGrid();
    QFrame *buildDataSourcesPanel();
    QWidget *buildTeamPanel();
    QFrame *buildInstitutionalSupportPanel();

    QCheckBox *m_dontShowAgainCheck;
};

#endif // WELCOMEDIALOG_H
