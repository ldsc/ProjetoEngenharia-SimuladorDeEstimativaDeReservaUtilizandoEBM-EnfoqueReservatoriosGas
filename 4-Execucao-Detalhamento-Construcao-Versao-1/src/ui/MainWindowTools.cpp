// Menu Ferramentas de MainWindow: busca de similaridade/origem e sugestao
// do tipo das amostras "Outro". Separado
// de MainWindowMenuBar.cpp so por tamanho de arquivo (convencoes do projeto). A
// biblioteca de referencia (Biomarker Guide) entra sozinha ao abrir o
// banco - ver MainWindow::MainWindow.
#include "MainWindow.h"
#include "DatabaseBackup.h"
#include "DatabaseManager.h"
#include "OriginSearchService.h"

#include "ChromatogramRunRepository.h"
#include "GeochemistryService.h"
#include "Oil.h"
#include "OilService.h"
#include "OriginSearchDialog.h"
#include "ProfileIntegrationService.h"
#include "SampleGroupService.h"
#include "SampleNameNormalizer.h"

#include <QApplication>
#include <QMap>
#include <QMessageBox>
#include <QPair>
#include <QSignalBlocker>

void MainWindow::onOriginSearch()
{
    OriginSearchDialog dialog(m_oilService.get(), m_geochemistryService.get(), m_groupService.get(), -1, this);
    dialog.exec();
}

// Amostras "Outro" (codigo fora das convencoes do LabGeo, importadas antes
// da sugestao automatica): calcula o tipo pelos cromatogramas
// (OilOriginClassifier), mostra a contagem e so grava se o usuario
// confirmar. Indeterminadas continuam "Outro".
void MainWindow::onSuggestTypes()
{
    suggestOutroTypes();
    onReviewTypeDisagreements();
}

void MainWindow::suggestOutroTypes()
{
    QApplication::setOverrideCursor(Qt::WaitCursor);
    QVector<QPair<std::shared_ptr<Oil>, QString>> changes;
    QMap<QString, int> counts;
    int undetermined = 0;
    QVector<std::shared_ptr<Oil>> undeterminedOils;
    for (const auto &oil : m_oilService->getAllOils()) {
        // Nome revelador (ppm de desemulsificante, rocha): vale mesmo que a
        // amostra ja tenha outro tipo (veio de uma sugestao anterior).
        const QString byName = SampleNameNormalizer::typeFromName(oil->name());
        if (!byName.isEmpty() && byName != oil->type()) {
            changes.append({oil, byName});
            counts[byName]++;
            continue;
        }
        if (oil->type() != QLatin1String("Outro") || SampleNameNormalizer::isAnalyticalStandard(oil->name()))
            continue;
        const QString type = m_integrationService->suggestOrigin(oil->id()).oilType();
        if (type.isEmpty()) {
            undeterminedOils << oil;
            continue;
        }
        changes.append({oil, type});
        counts[type]++;
    }
    // O perfil nao decidiu: tenta o consenso das amostras mais parecidas do
    // banco (razoes de biomarcadores, OriginSearchService).
    if (!undeterminedOils.isEmpty()) {
        QVector<int> ids;
        for (const auto &oil : undeterminedOils)
            ids << oil->id();
        const QHash<int, OriginSearchResult> found = m_originSearchService->searchMany(ids);
        for (const auto &oil : undeterminedOils) {
            const QString type = found.contains(oil->id()) ? OriginSearchService::neighborType(found.value(oil->id())) : QString();
            if (type.isEmpty()) {
                ++undetermined;
                continue;
            }
            changes.append({oil, type});
            counts[type + tr(" (pelos vizinhos)")]++;
        }
    }
    QApplication::restoreOverrideCursor();
    if (changes.isEmpty()) {
        QMessageBox::information(this, tr("Sugerir tipo"),
            tr("Nenhuma amostra \"Outro\" com dados suficientes para sugerir um tipo (%1 indeterminadas).")
                .arg(undetermined));
        return;
    }
    QStringList lines;
    for (auto it = counts.constBegin(); it != counts.constEnd(); ++it)
        lines << QStringLiteral("  %1: %2").arg(it.key()).arg(it.value());
    const auto answer = QMessageBox::question(this, tr("Sugerir tipo"),
        tr("Pelos cromatogramas (critérios do artigo do MPB), %1 amostras \"Outro\" podem mudar de tipo:\n%2\n\n"
           "%3 continuam \"Outro\" (dados insuficientes).\n\nÓleo de reservatório biodegradado também aparece "
           "como \"Derramado\"; os motivos de cada amostra estão na aba Classificação.\n\nAplicar?")
            .arg(changes.size())
            .arg(lines.join(QLatin1Char('\n')))
            .arg(undetermined));
    if (answer != QMessageBox::Yes)
        return;
    QApplication::setOverrideCursor(Qt::WaitCursor);
    // Uma transacao e um oilsChanged so no fim (cada updateOil emitiria o
    // seu e recarregaria as onze abas mil vezes).
    if (!backupDatabase(DatabaseManager::instance().getDatabase(), QStringLiteral("tipos"))) {
        QApplication::restoreOverrideCursor();
        QMessageBox::warning(this, tr("Banco de Dados"), backupFailureMessage());
        return;
    }
    m_runRepository->beginBatch();
    {
        const QSignalBlocker blocker(m_oilService.get());
        for (const auto &change : changes) {
            Oil edited = *change.first;
            edited.setType(change.second);
            m_oilService->updateOil(edited);
        }
    }
    m_runRepository->commitBatch();
    QApplication::restoreOverrideCursor();
    emit m_oilService->oilsChanged();
}
