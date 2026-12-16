// Moldura de MainWindow no estilo de software de engenharia (GEO5,
// Techlog): barra de ferramentas com icones, painel de "modos" a direita
// (as abas, numeradas e agrupadas por fluxo de trabalho) e barra de status.
// As abas continuam sendo um QTabWidget (refreshAllTabs(), boas-vindas e
// capturas de tela dependem dele) - so a barra de abas fica escondida e o
// painel de modos comanda o indice.
#include "MainWindow.h"

#include "DatabaseManager.h"
#include "OilService.h"

#include <QAction>
#include <QApplication>
#include <QDockWidget>
#include <QFileInfo>
#include <QLabel>
#include <QListWidget>
#include <QShortcut>
#include <QStatusBar>
#include <QStyle>
#include <QTabBar>
#include <QTabWidget>
#include <QToolBar>

void MainWindow::setupChrome()
{
    // --- Barra de ferramentas ------------------------------------------
    auto *toolbar = addToolBar(tr("Principal"));
    toolbar->setObjectName(QStringLiteral("mainToolBar"));
    toolbar->setMovable(false);
    toolbar->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
    toolbar->setIconSize(QSize(24, 24));
    const QStyle *st = style();
    toolbar->addAction(st->standardIcon(QStyle::SP_FileIcon), tr("Novo banco"), this, &MainWindow::onNewDatabase);
    toolbar->addAction(st->standardIcon(QStyle::SP_DialogOpenButton), tr("Abrir banco"), this,
        &MainWindow::onOpenDatabase);
    toolbar->addAction(st->standardIcon(QStyle::SP_DirOpenIcon), tr("Mesclar"), this, &MainWindow::onMergeDatabase);
    toolbar->addSeparator();
    toolbar->addAction(st->standardIcon(QStyle::SP_ArrowDown), tr("Importar cromatogramas"), this,
        &MainWindow::onImportChromatograms);
    toolbar->addAction(st->standardIcon(QStyle::SP_FileDialogContentsView), tr("Buscar origem"), this,
        &MainWindow::onOriginSearch);
    toolbar->addAction(st->standardIcon(QStyle::SP_FileDialogDetailedView), tr("Sugerir tipos"), this,
        &MainWindow::onSuggestTypes);

    // --- Painel de modos (as abas) ---------------------------------------
    m_tabs->tabBar()->hide();
    auto *dock = new QDockWidget(tr("Modos"), this);
    dock->setObjectName(QStringLiteral("modesDock"));
    dock->setFeatures(QDockWidget::NoDockWidgetFeatures);
    m_modes = new QListWidget(dock);
    m_modes->setObjectName(QStringLiteral("modesList"));
    m_modes->setFocusPolicy(Qt::NoFocus);

    struct Group { const char *title; QVector<int> tabs; };
    const QVector<Group> groups = {
        { QT_TR_NOOP("Visão geral"), { TabIndexDashboard } },
        { QT_TR_NOOP("Dados"), { TabIndexLibrary, 6, 10 } },
        { QT_TR_NOOP("Análise"), { TabIndexComparison, 3, 4, 8 } },
        { QT_TR_NOOP("Resultados"), { 7, 9, 5 } },
    };
    int number = 1;
    for (const Group &group : groups) {
        auto *header = new QListWidgetItem(tr(group.title).toUpper());
        header->setFlags(Qt::NoItemFlags);
        header->setData(Qt::UserRole + 1, true);
        m_modes->addItem(header);
        for (int tab : group.tabs) {
            auto *item = new QListWidgetItem(QStringLiteral("%1  %2").arg(number++).arg(m_tabs->tabText(tab)));
            item->setData(Qt::UserRole, tab);
            m_modes->addItem(item);
        }
    }
    dock->setWidget(m_modes);
    addDockWidget(Qt::RightDockWidgetArea, dock);
    dock->setMinimumWidth(210);
    dock->setMaximumWidth(260);

    auto selectMode = [this](int tab) {
        QSignalBlocker block(m_modes);
        for (int row = 0; row < m_modes->count(); ++row) {
            if (m_modes->item(row)->data(Qt::UserRole).toInt() == tab
                && !m_modes->item(row)->data(Qt::UserRole + 1).toBool()) {
                m_modes->setCurrentRow(row);
                return;
            }
        }
    };
    connect(m_modes, &QListWidget::currentItemChanged, this, [this](QListWidgetItem *item) {
        if (item && item->flags() != Qt::NoItemFlags)
            m_tabs->setCurrentIndex(item->data(Qt::UserRole).toInt());
    });
    connect(m_tabs, &QTabWidget::currentChanged, this, selectMode);

    // Ctrl+1..9 (e Ctrl+0 para o 10o) trocam de modo, na numeracao da lista.
    {
        QVector<int> order;
        for (int row = 0; row < m_modes->count(); ++row)
            if (!m_modes->item(row)->data(Qt::UserRole + 1).toBool())
                order << m_modes->item(row)->data(Qt::UserRole).toInt();
        for (int i = 0; i < order.size() && i < 10; ++i) {
            const Qt::Key key = i == 9 ? Qt::Key_0 : static_cast<Qt::Key>(Qt::Key_1 + i);
            auto *shortcut = new QShortcut(QKeySequence(Qt::CTRL | key), this);
            const int tab = order.at(i);
            connect(shortcut, &QShortcut::activated, this, [this, tab] { m_tabs->setCurrentIndex(tab); });
        }
    }
    selectMode(m_tabs->currentIndex());

    // --- Barra de status -----------------------------------------------
    m_statusDb = new QLabel(this);
    m_statusCount = new QLabel(this);
    statusBar()->addWidget(m_statusDb, 1);
    statusBar()->addPermanentWidget(m_statusCount);
    updateStatusBar();
    connect(m_oilService.get(), &OilService::oilsChanged, this, &MainWindow::updateStatusBar);
}

void MainWindow::updateStatusBar()
{
    if (!m_statusDb)
        return;
    const QString path = DatabaseManager::instance().getDatabase().databaseName();
    m_statusDb->setText(tr("Banco: %1").arg(QFileInfo(path).fileName()));
    m_statusDb->setToolTip(path);
    m_statusCount->setText(tr("%n amostra(s)", nullptr, int(m_oilService->getAllOils().size())));
}
