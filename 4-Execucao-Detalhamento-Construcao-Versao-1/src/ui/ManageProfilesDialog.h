#ifndef MANAGEPROFILESDIALOG_H
#define MANAGEPROFILESDIALOG_H

#include "DatabaseProfileManager.h"

#include <QDialog>

class QTableWidget;

// Dialogo "Gerenciar Bancos/Perfis" (Fase 7, passo 3), aberto pelo menu
// Arquivo (ver MainWindowMenuBar.cpp). Lista os perfis conhecidos
// (DatabaseProfileManager) e oferece novo/importar/exportar/remover/abrir.
//
// "Abrir" nao troca o banco desta janela - lanca uma nova instancia do
// executavel (QProcess::startDetached) com --database <caminho>, mesmo
// desenho decidido pra Fase 7 (main.cpp): cada perfil abre em janela/
// processo proprio e independente, como o Inkscape faz ao abrir um
// arquivo. A janela atual (e o banco que ela tem aberto) continuam
// intocados; so depois do processo novo iniciar, DatabaseProfileManager::
// registrarAcesso() atualiza o lastAccessedAt do perfil aberto.
//
// Sem diagrama formal - uml/classes.puml so cobre dominio/persistencia/
// negocio, nao a camada de interface.
class ManageProfilesDialog : public QDialog
{
    Q_OBJECT

public:
    explicit ManageProfilesDialog(QWidget *parent = nullptr);

private slots:
    void onNewProfile();
    void onImport();
    void onExport();
    void onRemove();
    void onOpen();

private:
    void setupUi();
    void refresh();
    QString selectedProfileId() const;

    DatabaseProfileManager m_manager;
    QTableWidget *m_table;
};

#endif // MANAGEPROFILESDIALOG_H
