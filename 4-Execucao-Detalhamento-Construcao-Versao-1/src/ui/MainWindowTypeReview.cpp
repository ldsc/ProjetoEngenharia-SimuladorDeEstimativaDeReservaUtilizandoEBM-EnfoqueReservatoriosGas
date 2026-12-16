// Revisao dos tipos ja atribuidos: amostras cujo tipo discorda do consenso das
// mais parecidas do banco (OriginSearchService::neighborType). Nada e' mudado
// sem o usuario marcar item por item - um tipo pode estar certo e os vizinhos
// errados (ex.: oleo de reservatorio biodegradado parece derramado).
#include "MainWindow.h"
#include "DatabaseBackup.h"
#include "DatabaseManager.h"
#include "OriginSearchService.h"

#include "ChromatogramRunRepository.h"
#include "Oil.h"
#include "OilService.h"
#include "ReferenceLibraryService.h"
#include "SampleNameNormalizer.h"

#include <QApplication>
#include <QDialog>
#include <QDialogButtonBox>
#include <QLabel>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QSignalBlocker>
#include <QVBoxLayout>

void MainWindow::onReviewTypeDisagreements()
{
    QApplication::setOverrideCursor(Qt::WaitCursor);
    QVector<std::shared_ptr<Oil>> subjects;
    QVector<int> ids;
    for (const auto &oil : m_oilService->getAllOils()) {
        if (oil->type() == QLatin1String("Outro") || ReferenceLibraryService::isLibraryOil(oil->name())
            || SampleNameNormalizer::isAnalyticalStandard(oil->name()))
            continue;
        subjects << oil;
        ids << oil->id();
    }
    const QHash<int, OriginSearchResult> found = m_originSearchService->searchMany(ids, 8, 3);
    struct Row { std::shared_ptr<Oil> oil; QString target; QString text; };
    QVector<Row> rows;
    for (const auto &oil : subjects) {
        if (!found.contains(oil->id()))
            continue;
        const OriginSearchResult &r = found.value(oil->id());
        const QString target = OriginSearchService::neighborType(r);
        if (target.isEmpty() || target == oil->type())
            continue;
        QStringList near;
        for (int i = 0; i < r.matches.size() && i < 3; ++i)
            near << QStringLiteral("%1 [%2] r=%3").arg(r.matches.at(i).name.left(24), r.matches.at(i).type)
                        .arg(r.matches.at(i).r, 0, 'f', 2);
        rows.append({oil, target, QStringLiteral("%1: %2 → %3  (%4)").arg(oil->name(), oil->type(), target,
                                      near.join(QStringLiteral("; ")))});
    }
    QApplication::restoreOverrideCursor();
    if (rows.isEmpty()) {
        QMessageBox::information(this, tr("Revisar tipos"),
            tr("Nenhuma amostra tem tipo diferente do consenso das mais parecidas."));
        return;
    }

    QDialog dialog(this);
    dialog.setWindowTitle(tr("Revisar tipos"));
    dialog.resize(900, 520);
    auto *layout = new QVBoxLayout(&dialog);
    auto *intro = new QLabel(tr("%1 amostras têm tipo diferente do consenso das 3 mais parecidas do banco (razões de "
                                "biomarcadores, r ≥ 0,80). Marque as que devem mudar - nada vem marcado: óleo de "
                                "reservatório biodegradado, por exemplo, parece derramado sem ser.").arg(rows.size()),
        &dialog);
    intro->setWordWrap(true);
    layout->addWidget(intro);
    auto *list = new QListWidget(&dialog);
    for (const Row &row : rows) {
        auto *item = new QListWidgetItem(row.text, list);
        item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
        item->setCheckState(Qt::Unchecked);
    }
    layout->addWidget(list, 1);
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    buttons->button(QDialogButtonBox::Ok)->setText(tr("Aplicar marcadas"));
    buttons->button(QDialogButtonBox::Cancel)->setText(tr("Fechar"));
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    layout->addWidget(buttons);
    if (dialog.exec() != QDialog::Accepted)
        return;

    QApplication::setOverrideCursor(Qt::WaitCursor);
    int applied = 0;
    if (!backupDatabase(DatabaseManager::instance().getDatabase(), QStringLiteral("tipos"))) {
        QApplication::restoreOverrideCursor();
        QMessageBox::warning(this, tr("Banco de Dados"), backupFailureMessage());
        return;
    }
    m_runRepository->beginBatch();
    {
        const QSignalBlocker blocker(m_oilService.get());
        for (int i = 0; i < rows.size(); ++i) {
            if (list->item(i)->checkState() != Qt::Checked)
                continue;
            Oil edited = *rows.at(i).oil;
            edited.setType(rows.at(i).target);
            applied += m_oilService->updateOil(edited) ? 1 : 0;
        }
    }
    m_runRepository->commitBatch();
    QApplication::restoreOverrideCursor();
    if (applied > 0)
        emit m_oilService->oilsChanged();
}
