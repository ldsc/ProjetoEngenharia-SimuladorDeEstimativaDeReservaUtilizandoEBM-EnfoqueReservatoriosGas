#ifndef MERGEDATABASEDIALOG_H
#define MERGEDATABASEDIALOG_H

#include "MergeOilPreview.h"
#include "MergeService.h"

#include <QDialog>
#include <QVector>

class QLabel;
class QPushButton;
class QTableWidget;

// Dialogo "Mesclar Banco de Dados" (Fase 7), aberto pelo menu Arquivo >
// "Mesclar Banco Externo..." - conceito distinto de "Gerenciar Bancos/
// Perfis..." (ManageProfilesDialog): mesclar TRAZ registros de um .db
// externo pra dentro do banco atual (MergeService::mergeOils), perfis
// TROCAM qual banco esta ativo (abre uma janela nova) - fluxos
// diferentes de proposito, por isso itens de menu separados.
//
// dialog.exec() so devolve QDialog::Accepted depois de uma mesclagem
// bem sucedida (resumo ja exibido e reconhecido pelo usuario) -
// MainWindow::onMergeDatabase() usa isso pra saber quando atualizar a
// aba Biblioteca (os oleos novos entram direto no banco via SQL, sem
// passar por OilService - o cache so reflete depois de um refresh()).
//
// Sem diagrama formal - uml/classes.puml so cobre dominio/persistencia/
// negocio, nao a camada de interface.
class MergeDatabaseDialog : public QDialog
{
    Q_OBJECT

public:
    explicit MergeDatabaseDialog(QWidget *parent = nullptr);

private slots:
    void onSelectFile();
    void onSelectAll();
    void onClearSelection();
    void onMergeSelected();

private:
    enum Column {
        ColumnCheck = 0,
        ColumnName,
        ColumnCountry,
        ColumnBasin,
        ColumnType,
        ColumnStatus,
        ColumnCount,
    };

    void setupUi();
    void populateTable(const QVector<MergeOilPreview> &oils);
    QList<int> selectedIds() const;

    MergeService m_service;
    QString m_externalPath;

    QLabel *m_fileLabel;
    QTableWidget *m_table;
    QPushButton *m_selectAllButton;
    QPushButton *m_clearSelectionButton;
    QPushButton *m_mergeButton;
};

#endif // MERGEDATABASEDIALOG_H
