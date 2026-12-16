// refreshAllTabs() de MainWindow - separado de MainWindowMenuBar.cpp (onde
// switchDatabase() vive) so por tamanho de arquivo (convencoes do projeto: ~150
// linhas), mesmo padrao ja usado pelas outras divisoes desta classe
// (MainWindowMenuBarLanguage.cpp etc.).
#include "MainWindow.h"

#include "ChartsWidget.h"
#include "ChromatogramsWidget.h"
#include "ClassificationWidget.h"
#include "ComparisonWidget.h"
#include "DashboardWidget.h"
#include "GeochemistryTableWidget.h"
#include "MapWidget.h"
#include "MultivariateAnalysisWidget.h"
#include "OilLibraryWidget.h"
#include "OilService.h"
#include "ReportsWidget.h"
#include "StatisticsWidget.h"

#include <QTabWidget>
#include <QWidget>

void MainWindow::refreshAllTabs()
{
    // Achado C5 da auditoria: uma unica recarga do cache aqui, antes do
    // laco - cada refresh() das nove abas comecava com o proprio
    // refreshCache(), e getAllOils() traz os BLOBs de FID/MS de toda
    // amostra: nove leituras completas do banco por mutacao. As abas agora
    // so leem o cache ja recarregado.
    m_oilService->refreshCache();
    for (int i = 0; i < m_tabs->count(); ++i) {
        QWidget *tab = m_tabs->widget(i);
        if (auto *w = qobject_cast<DashboardWidget *>(tab)) {
            w->refresh();
        } else if (auto *w = qobject_cast<OilLibraryWidget *>(tab)) {
            w->refresh();
        } else if (auto *w = qobject_cast<ComparisonWidget *>(tab)) {
            w->refresh();
        } else if (auto *w = qobject_cast<StatisticsWidget *>(tab)) {
            w->refresh();
        } else if (auto *w = qobject_cast<ClassificationWidget *>(tab)) {
            w->refresh();
        } else if (auto *w = qobject_cast<ReportsWidget *>(tab)) {
            w->refresh();
        } else if (auto *w = qobject_cast<GeochemistryTableWidget *>(tab)) {
            w->refresh();
        } else if (auto *w = qobject_cast<MapWidget *>(tab)) {
            w->refresh();
        } else if (auto *w = qobject_cast<MultivariateAnalysisWidget *>(tab)) {
            w->refresh();
        } else if (auto *w = qobject_cast<ChartsWidget *>(tab)) {
            w->refresh();
        } else if (auto *w = qobject_cast<ChromatogramsWidget *>(tab)) {
            w->refresh();
        }
    }
    updateStatusBar();
}
