#ifndef SAMPLEGROUPSDIALOG_H
#define SAMPLEGROUPSDIALOG_H

#include "SampleGroup.h"

#include <QDialog>
#include <QVector>

class OilService;
class ProfileIntegrationService;
class SampleGroupService;
class QCheckBox;
class QLineEdit;
class QListWidget;
class QPushButton;

// "Gerenciar grupos": cria/edita os grupos de amostras usados em todos os
// graficos (nome, cor, se e' grupo de referencia, membros). Atalhos para
// criar grupos de uma vez: um por tipo de amostra ou um por operador -
// para amostras antigas, sem planilha, o operador e' o jeito pratico de
// agrupar.
class SampleGroupsDialog : public QDialog
{
    Q_OBJECT

public:
    SampleGroupsDialog(OilService *oilService, SampleGroupService *groupService,
        ProfileIntegrationService *integrationService, QWidget *parent = nullptr);

private slots:
    void onGroupSelected();
    void onNewGroup();
    void onDeleteGroup();
    void onSaveGroup();
    void onPickColor();
    void onFilterMembers(const QString &text);
    void onGroupsByType();
    void onGroupsByOperator();

private:
    void reloadGroups(int selectId = -1);
    void createGroups(const QMap<QString, QVector<int>> &members, bool referenceForNatural);

    OilService *m_oilService;
    SampleGroupService *m_groupService;
    ProfileIntegrationService *m_integrationService;
    QVector<SampleGroup> m_groups;
    QListWidget *m_groupList;
    QLineEdit *m_nameEdit;
    QPushButton *m_colorButton;
    QCheckBox *m_referenceCheck;
    QLineEdit *m_memberFilter;
    QListWidget *m_memberList;
    QString m_color;
};

#endif // SAMPLEGROUPSDIALOG_H
