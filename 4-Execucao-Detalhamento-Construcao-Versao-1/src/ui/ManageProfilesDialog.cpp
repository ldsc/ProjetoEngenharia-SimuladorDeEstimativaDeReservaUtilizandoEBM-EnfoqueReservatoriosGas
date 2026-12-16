#include "ManageProfilesDialog.h"
#include "DatabaseManager.h"
#include "ThemeManager.h"

#include <QAbstractItemView>
#include <QCoreApplication>
#include <QDialogButtonBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QProcess>
#include <QPushButton>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>

namespace {
enum Column {
    ColumnName = 0,
    ColumnLastAccessed,
    ColumnCount,
};
}

ManageProfilesDialog::ManageProfilesDialog(QWidget *parent)
    : QDialog(parent)
    , m_table(nullptr)
{
    setupUi();
    refresh();
}

void ManageProfilesDialog::setupUi()
{
    setWindowTitle(tr("Gerenciar Bancos/Perfis"));

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(ThemeManager::spacingLG(), ThemeManager::spacingLG(),
        ThemeManager::spacingLG(), ThemeManager::spacingLG());
    layout->setSpacing(ThemeManager::spacing());

    auto *introLabel = new QLabel(
        tr("Cada perfil é um arquivo de banco próprio. \"Abrir\" inicia uma nova "
           "janela para o perfil escolhido - esta janela continua com o banco atual."),
        this);
    introLabel->setWordWrap(true);
    layout->addWidget(introLabel);

    m_table = new QTableWidget(this);
    m_table->setObjectName(QStringLiteral("profilesTable"));
    m_table->setColumnCount(ColumnCount);
    m_table->setHorizontalHeaderLabels({tr("Nome"), tr("Último acesso")});
    m_table->horizontalHeader()->setSectionResizeMode(ColumnName, QHeaderView::Stretch);
    m_table->verticalHeader()->setVisible(false);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    // Grade completa trocada por listras alternadas - mesmo padrao aplicado
    // em todo QTableWidget do programa (Planejamento.md, Bloco 5).
    m_table->setShowGrid(false);
    m_table->setAlternatingRowColors(true);
    layout->addWidget(m_table, 1);

    auto *actionsRow = new QHBoxLayout();
    auto *newButton = new QPushButton(tr("Novo Perfil"), this);
    newButton->setObjectName(QStringLiteral("newProfileButton"));
    auto *importButton = new QPushButton(tr("Importar..."), this);
    importButton->setObjectName(QStringLiteral("importButton"));
    auto *exportButton = new QPushButton(tr("Exportar..."), this);
    exportButton->setObjectName(QStringLiteral("exportButton"));
    auto *removeButton = new QPushButton(tr("Remover"), this);
    removeButton->setObjectName(QStringLiteral("removeButton"));
    auto *openButton = new QPushButton(tr("Abrir"), this);
    openButton->setObjectName(QStringLiteral("openButton"));
    connect(newButton, &QPushButton::clicked, this, &ManageProfilesDialog::onNewProfile);
    connect(importButton, &QPushButton::clicked, this, &ManageProfilesDialog::onImport);
    connect(exportButton, &QPushButton::clicked, this, &ManageProfilesDialog::onExport);
    connect(removeButton, &QPushButton::clicked, this, &ManageProfilesDialog::onRemove);
    connect(openButton, &QPushButton::clicked, this, &ManageProfilesDialog::onOpen);
    actionsRow->addWidget(newButton);
    actionsRow->addWidget(importButton);
    actionsRow->addWidget(exportButton);
    actionsRow->addWidget(removeButton);
    actionsRow->addStretch();
    actionsRow->addWidget(openButton);
    layout->addLayout(actionsRow);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(buttons);

    resize(560, 420);
}

void ManageProfilesDialog::refresh()
{
    const QVector<DatabaseProfile> profiles = m_manager.listarPerfis();
    m_table->setRowCount(profiles.size());
    for (int row = 0; row < profiles.size(); ++row) {
        const DatabaseProfile &profile = profiles.at(row);

        // id no UserRole - nome de exibicao nao e garantido unico (nada
        // impede dois perfis com o mesmo nome), entao a linha precisa de
        // uma forma segura de identificar qual perfil ela representa.
        auto *nameItem = new QTableWidgetItem(profile.name);
        nameItem->setData(Qt::UserRole, profile.id);
        m_table->setItem(row, ColumnName, nameItem);

        const QString lastAccessed = profile.lastAccessedAt.isValid()
            ? profile.lastAccessedAt.toString(QStringLiteral("dd/MM/yyyy HH:mm"))
            : tr("-");
        m_table->setItem(row, ColumnLastAccessed, new QTableWidgetItem(lastAccessed));
    }
}

QString ManageProfilesDialog::selectedProfileId() const
{
    const int row = m_table->currentRow();
    if (row < 0)
        return QString();
    QTableWidgetItem *nameItem = m_table->item(row, ColumnName);
    return nameItem ? nameItem->data(Qt::UserRole).toString() : QString();
}

void ManageProfilesDialog::onNewProfile()
{
    bool ok = false;
    const QString name = QInputDialog::getText(this, tr("Novo Perfil"),
        tr("Nome de exibição do novo perfil:"), QLineEdit::Normal, QString(), &ok);
    if (!ok || name.trimmed().isEmpty())
        return;

    const QString id = m_manager.criarPerfil(name.trimmed());
    if (id.isEmpty()) {
        QMessageBox::warning(this, tr("Erro ao criar perfil"), m_manager.lastError());
        return;
    }
    refresh();
}

void ManageProfilesDialog::onImport()
{
    const QString sourcePath = QFileDialog::getOpenFileName(this, tr("Importar Banco de Dados"),
        QString(), tr("Banco de dados (*.db)"));
    if (sourcePath.isEmpty())
        return;

    bool ok = false;
    const QString defaultName = QFileInfo(sourcePath).completeBaseName();
    const QString name = QInputDialog::getText(this, tr("Importar Perfil"),
        tr("Nome de exibição para o perfil importado:"), QLineEdit::Normal, defaultName, &ok);
    if (!ok || name.trimmed().isEmpty())
        return;

    const QString id = m_manager.importarPerfil(sourcePath, name.trimmed());
    if (id.isEmpty()) {
        QMessageBox::warning(this, tr("Erro ao importar perfil"), m_manager.lastError());
        return;
    }
    refresh();
}

void ManageProfilesDialog::onExport()
{
    const QString id = selectedProfileId();
    if (id.isEmpty()) {
        QMessageBox::information(this, tr("Exportar Perfil"), tr("Selecione um perfil na lista."));
        return;
    }

    QTableWidgetItem *nameItem = m_table->item(m_table->currentRow(), ColumnName);
    // "perfil" e so um nome de arquivo sugerido no file picker (usuario
    // edita livremente antes de salvar) - sem comparacao/persistencia
    // como chave em lugar nenhum, diferente de "razao"/"area"
    // (CorrelationDialog) e "FID"/"MS" (GeochemistryTableWidget), que
    // ficam de fora do tr() de proposito (Fase 11, Planejamento.md).
    const QString suggestedName = nameItem
        ? nameItem->text() + QStringLiteral(".db")
        : tr("perfil") + QStringLiteral(".db");
    const QString destPath = QFileDialog::getSaveFileName(this, tr("Exportar Banco de Dados"),
        suggestedName, tr("Banco de dados (*.db)"));
    if (destPath.isEmpty())
        return;

    if (!m_manager.exportarPerfil(id, destPath)) {
        QMessageBox::warning(this, tr("Erro ao exportar perfil"), m_manager.lastError());
        return;
    }
    QMessageBox::information(this, tr("Exportar Perfil"), tr("Perfil exportado para:\n%1").arg(destPath));
}

void ManageProfilesDialog::onRemove()
{
    const QString id = selectedProfileId();
    if (id.isEmpty()) {
        QMessageBox::information(this, tr("Remover Perfil"), tr("Selecione um perfil na lista."));
        return;
    }
    QTableWidgetItem *nameItem = m_table->item(m_table->currentRow(), ColumnName);
    const QString name = nameItem ? nameItem->text() : id;

    const auto confirmReply = QMessageBox::warning(this, tr("Remover Perfil"),
        tr("Remover o perfil \"%1\" do registro? Não é possível desfazer.").arg(name),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (confirmReply != QMessageBox::Yes)
        return;

    const auto deleteFileReply = QMessageBox::question(this, tr("Remover Perfil"),
        tr("Apagar também o arquivo .db deste perfil do disco?"),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    const bool deleteFile = deleteFileReply == QMessageBox::Yes;

    if (!m_manager.removerPerfil(id, deleteFile)) {
        QMessageBox::warning(this, tr("Erro ao remover perfil"), m_manager.lastError());
        return;
    }
    refresh();
}

void ManageProfilesDialog::onOpen()
{
    const QString id = selectedProfileId();
    if (id.isEmpty()) {
        QMessageBox::information(this, tr("Abrir Perfil"), tr("Selecione um perfil na lista."));
        return;
    }

    QString path;
    for (const DatabaseProfile &profile : m_manager.listarPerfis()) {
        if (profile.id == id) {
            path = profile.path;
            break;
        }
    }
    if (path.isEmpty())
        return;

    // Mesmo desenho de --database (main.cpp, Fase 7 passo 1): nova
    // instancia, janela e processo proprios - nao afeta esta janela nem
    // o banco que ela tem aberto (Inkscape ao abrir um arquivo).
    const bool started = QProcess::startDetached(QCoreApplication::applicationFilePath(),
        {QStringLiteral("--database"), path});
    if (!started) {
        QMessageBox::warning(this, tr("Abrir Perfil"),
            tr("Não foi possível iniciar uma nova instância do programa."));
        return;
    }

    // Perfil aberto vira o que uma proxima abertura simples (sem
    // --database) carrega por padrao - mesmo raciocinio do bug corrigido
    // em MainWindow::switchDatabase() (MainWindowMenuBar.cpp): sem
    // persistir aqui tambem, reabrir o programa direto (nao pela janela
    // de perfis) sempre voltava pro banco padrao vazio, nunca pro ultimo
    // perfil realmente usado.
    DatabaseManager::setLastUsedPath(path);
    m_manager.registrarAcesso(id);
    refresh();
}
