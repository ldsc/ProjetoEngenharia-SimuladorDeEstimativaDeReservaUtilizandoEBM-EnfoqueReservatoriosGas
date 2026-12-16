#include "SampleGroupsDialog.h"

#include "Oil.h"
#include "OilService.h"
#include "ProfileIntegrationService.h"
#include "SampleGroupService.h"

#include <QCheckBox>
#include <QColorDialog>
#include <QDialogButtonBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>

namespace {
QIcon swatch(const QString &color)
{
    QPixmap pixmap(14, 14);
    pixmap.fill(QColor(color));
    return QIcon(pixmap);
}
}

SampleGroupsDialog::SampleGroupsDialog(OilService *oilService, SampleGroupService *groupService,
    ProfileIntegrationService *integrationService, QWidget *parent)
    : QDialog(parent)
    , m_oilService(oilService)
    , m_groupService(groupService)
    , m_integrationService(integrationService)
{
    setWindowTitle(tr("Grupos de amostras"));
    resize(820, 560);
    auto *layout = new QHBoxLayout(this);

    auto *left = new QVBoxLayout();
    left->addWidget(new QLabel(tr("Grupos"), this));
    m_groupList = new QListWidget(this);
    connect(m_groupList, &QListWidget::currentRowChanged, this, &SampleGroupsDialog::onGroupSelected);
    left->addWidget(m_groupList);
    auto *newButton = new QPushButton(tr("Novo grupo"), this);
    auto *deleteButton = new QPushButton(tr("Excluir grupo"), this);
    auto *byType = new QPushButton(tr("Criar um grupo por tipo"), this);
    auto *byOperator = new QPushButton(tr("Criar um grupo por operador"), this);
    connect(newButton, &QPushButton::clicked, this, &SampleGroupsDialog::onNewGroup);
    connect(deleteButton, &QPushButton::clicked, this, &SampleGroupsDialog::onDeleteGroup);
    connect(byType, &QPushButton::clicked, this, &SampleGroupsDialog::onGroupsByType);
    connect(byOperator, &QPushButton::clicked, this, &SampleGroupsDialog::onGroupsByOperator);
    for (auto *b : {newButton, deleteButton, byType, byOperator})
        left->addWidget(b);
    layout->addLayout(left, 1);

    auto *right = new QVBoxLayout();
    auto *nameRow = new QHBoxLayout();
    m_nameEdit = new QLineEdit(this);
    m_colorButton = new QPushButton(tr("Cor..."), this);
    connect(m_colorButton, &QPushButton::clicked, this, &SampleGroupsDialog::onPickColor);
    nameRow->addWidget(new QLabel(tr("Nome:"), this));
    nameRow->addWidget(m_nameEdit, 1);
    nameRow->addWidget(m_colorButton);
    right->addLayout(nameRow);
    m_referenceCheck = new QCheckBox(tr("Grupo de referência (preto, tracejado no radar, como os óleos de Campos no artigo)"), this);
    right->addWidget(m_referenceCheck);
    m_memberFilter = new QLineEdit(this);
    m_memberFilter->setPlaceholderText(tr("Filtrar amostras..."));
    connect(m_memberFilter, &QLineEdit::textChanged, this, &SampleGroupsDialog::onFilterMembers);
    right->addWidget(m_memberFilter);
    m_memberList = new QListWidget(this);
    const QHash<int, QStringList> operators = m_integrationService->operatorsByOil();
    for (const auto &oil : m_oilService->getAllOils()) {
        const QString ops = operators.value(oil->id()).join(QStringLiteral(", "));
        auto *item = new QListWidgetItem(QStringLiteral("%1   [%2%3]").arg(oil->displayName(), oil->type(),
            ops.isEmpty() ? QString() : QStringLiteral(" · ") + ops), m_memberList);
        item->setData(Qt::UserRole, oil->id());
        item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
        item->setCheckState(Qt::Unchecked);
    }
    right->addWidget(m_memberList, 1);
    auto *saveButton = new QPushButton(tr("Salvar grupo"), this);
    connect(saveButton, &QPushButton::clicked, this, &SampleGroupsDialog::onSaveGroup);
    right->addWidget(saveButton);
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::accept);
    right->addWidget(buttons);
    layout->addLayout(right, 2);
    reloadGroups();
}

void SampleGroupsDialog::reloadGroups(int selectId)
{
    m_groups = m_groupService->getGroups();
    m_groupList->blockSignals(true);
    m_groupList->clear();
    int row = m_groups.isEmpty() ? -1 : 0;
    for (int i = 0; i < m_groups.size(); ++i) {
        const auto &g = m_groups.at(i);
        m_groupList->addItem(new QListWidgetItem(swatch(g.color),
            QStringLiteral("%1 (%2)").arg(g.name).arg(g.oilIds.size())));
        if (g.id == selectId)
            row = i;
    }
    m_groupList->blockSignals(false);
    m_groupList->setCurrentRow(row);
    if (row < 0)
        onNewGroup();
}

void SampleGroupsDialog::onGroupSelected()
{
    const int row = m_groupList->currentRow();
    if (row < 0 || row >= m_groups.size())
        return;
    const SampleGroup &g = m_groups.at(row);
    m_nameEdit->setText(g.name);
    m_color = g.color;
    m_colorButton->setIcon(swatch(m_color));
    m_referenceCheck->setChecked(g.isReference);
    for (int i = 0; i < m_memberList->count(); ++i) {
        auto *item = m_memberList->item(i);
        item->setCheckState(g.oilIds.contains(item->data(Qt::UserRole).toInt()) ? Qt::Checked : Qt::Unchecked);
    }
}

void SampleGroupsDialog::onNewGroup()
{
    m_groupList->blockSignals(true);
    m_groupList->setCurrentRow(-1);
    m_groupList->blockSignals(false);
    m_nameEdit->setText(tr("Grupo %1").arg(QChar(char16_t(u'A' + m_groups.size() % 26))));
    m_color = SampleGroupService::defaultColor(m_groups.size()).name();
    m_colorButton->setIcon(swatch(m_color));
    m_referenceCheck->setChecked(false);
    for (int i = 0; i < m_memberList->count(); ++i)
        m_memberList->item(i)->setCheckState(Qt::Unchecked);
    m_nameEdit->setFocus();
}

void SampleGroupsDialog::onSaveGroup()
{
    SampleGroup g;
    const int row = m_groupList->currentRow();
    if (row >= 0 && row < m_groups.size()) {
        g.id = m_groups.at(row).id;
        g.position = m_groups.at(row).position;
    } else {
        g.position = m_groups.size();
    }
    g.name = m_nameEdit->text().trimmed();
    g.color = m_color;
    g.isReference = m_referenceCheck->isChecked();
    for (int i = 0; i < m_memberList->count(); ++i)
        if (m_memberList->item(i)->checkState() == Qt::Checked)
            g.oilIds.append(m_memberList->item(i)->data(Qt::UserRole).toInt());
    if (!m_groupService->saveGroup(g)) {
        QMessageBox::warning(this, tr("Grupo"), m_groupService->lastError());
        return;
    }
    reloadGroups(g.id);
}

void SampleGroupsDialog::onDeleteGroup()
{
    const int row = m_groupList->currentRow();
    if (row < 0 || row >= m_groups.size())
        return;
    if (QMessageBox::question(this, tr("Excluir grupo"), tr("Excluir o grupo \"%1\"? As amostras não são apagadas.")
                                                         .arg(m_groups.at(row).name)) != QMessageBox::Yes)
        return;
    m_groupService->deleteGroup(m_groups.at(row).id);
    reloadGroups();
}

void SampleGroupsDialog::onPickColor()
{
    const QColor color = QColorDialog::getColor(QColor(m_color), this, tr("Cor do grupo"));
    if (color.isValid()) {
        m_color = color.name();
        m_colorButton->setIcon(swatch(m_color));
    }
}

void SampleGroupsDialog::onFilterMembers(const QString &text)
{
    for (int i = 0; i < m_memberList->count(); ++i)
        m_memberList->item(i)->setHidden(!m_memberList->item(i)->text().contains(text, Qt::CaseInsensitive));
}

void SampleGroupsDialog::createGroups(const QMap<QString, QVector<int>> &members, bool referenceForNatural)
{
    int index = m_groups.size();
    for (auto it = members.cbegin(); it != members.cend(); ++it) {
        SampleGroup g;
        g.name = it.key();
        for (const SampleGroup &existing : m_groups)
            if (existing.name == g.name)
                g.id = existing.id;
        g.isReference = referenceForNatural && it.key() == QStringLiteral("Óleo cru");
        g.color = g.isReference ? QStringLiteral("#000000") : SampleGroupService::defaultColor(index++).name();
        g.position = index;
        g.oilIds = it.value();
        m_groupService->saveGroup(g);
    }
    reloadGroups();
}

void SampleGroupsDialog::onGroupsByType()
{
    QMap<QString, QVector<int>> members;
    for (const auto &oil : m_oilService->getAllOils())
        members[oil->type()].append(oil->id());
    createGroups(members, true);
}

void SampleGroupsDialog::onGroupsByOperator()
{
    QMap<QString, QVector<int>> members;
    const QHash<int, QStringList> operators = m_integrationService->operatorsByOil();
    for (auto it = operators.cbegin(); it != operators.cend(); ++it)
        for (const QString &name : it.value())
            members[tr("Operador: %1").arg(name)].append(it.key());
    createGroups(members, false);
}
