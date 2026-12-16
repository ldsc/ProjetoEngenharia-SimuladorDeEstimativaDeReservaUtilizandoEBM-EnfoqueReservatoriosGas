#ifndef FIRSTRUNDIALOG_H
#define FIRSTRUNDIALOG_H

#include <QDialog>
#include <QString>

class QCheckBox;

// Dialogo de primeira execucao (estilo "escolher/criar arquivo" do
// Inkscape) - main.cpp mostra ANTES de MainWindow existir, so quando nao
// ha --database explicito e DatabaseManager::lastUsedPath() esta vazio ou
// aponta pra um arquivo que sumiu (main.cpp, mesma condicao que hoje cai
// silenciosamente no banco padrao). DatabaseManager::skipFirstRunDialog()/
// setSkipFirstRunDialog() cobrem o "Nao perguntar novamente".
//
// As 3 opcoes espelham o MESMO QFileDialog de MainWindow::onNewDatabase()/
// onOpenDatabase() (MainWindowMenuBar.cpp: mesmo titulo, mesmo filtro
// "*.db", mesma extensao apendada) - so que aqui ainda nao existe
// MainWindow pra chamar switchDatabase() em cima; o dialogo so devolve o
// caminho escolhido (chosenPath(), vazio = "usar o padrao") pra main.cpp
// resolver dbPath() do jeito de sempre.
//
// Sem diagrama formal - uml/classes.puml so cobre dominio/persistencia/
// negocio, nao a camada de interface (mesmo criterio de WelcomeDialog).
class FirstRunDialog : public QDialog
{
    Q_OBJECT

public:
    explicit FirstRunDialog(QWidget *parent = nullptr);

    // Caminho escolhido via "Criar Banco Novo"/"Abrir Banco Existente";
    // vazio se o usuario clicou em "Usar Banco Padrao" OU fechou o
    // dialogo sem escolher nada (X da janela, Esc) - main.cpp trata os
    // dois casos do mesmo jeito (cai no caminho padrao de sempre,
    // AppDataLocation), entao nao ha necessidade de distinguir accept()
    // de reject() aqui.
    QString chosenPath() const { return m_chosenPath; }

    // Estado do checkbox "Nao perguntar novamente" no momento em que o
    // dialogo fechou, por qualquer caminho (botao ou X/Esc) - o widget
    // ainda existe logo apos exec() retornar (so e destruido quando o
    // QDialog local de main.cpp sai de escopo).
    bool dontAskAgainChecked() const;

private slots:
    void onCreateNew();
    void onOpenExisting();
    void onUseDefault();

private:
    void setupUi();

    QString m_chosenPath;
    QCheckBox *m_dontAskAgainCheck;
};

#endif // FIRSTRUNDIALOG_H
