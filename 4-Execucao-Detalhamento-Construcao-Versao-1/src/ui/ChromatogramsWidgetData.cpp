// Dados, importacao de fotos e exportacao de ChromatogramsWidget.
// Separado de ChromatogramsWidget.cpp so por tamanho de arquivo.
#include "ChromatogramsWidget.h"

#include "CompoundMeasurement.h"
#include "FigureExporter.h"
#include "GeochemistryService.h"
#include "Oil.h"
#include "OilService.h"
#include "ProfileIntegrationService.h"
#include "ProfileReference.h"
#include "SampleGroupService.h"
#include "SampleNameNormalizer.h"

#include <QCheckBox>
#include <QFormLayout>
#include <QCoreApplication>
#include <QComboBox>
#include <QDirIterator>
#include <QDoubleSpinBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QLabel>
#include <QSet>
#include <QSignalBlocker>
#include <QResizeEvent>
#include <QSpinBox>

void ChromatogramsWidget::refresh()
{
    m_cache.clear();
    const int previous = m_groupFilter->currentData().toInt();
    m_groupFilter->blockSignals(true);
    m_groupFilter->clear();
    m_groupFilter->addItem(tr("Todas as amostras"), -1);
    for (const SampleGroup &g : m_groupService->getGroups())
        m_groupFilter->addItem(g.name, g.id);
    const int index = m_groupFilter->findData(previous);
    m_groupFilter->setCurrentIndex(index >= 0 ? index : 0);
    m_groupFilter->blockSignals(false);

    QSet<int> checked;
    for (int i = 0; i < m_sampleList->count(); ++i)
        if (m_sampleList->item(i)->checkState() == Qt::Checked)
            checked.insert(m_sampleList->item(i)->data(Qt::UserRole).toInt());
    QSet<int> withRuns, withFid;
    for (const ChromatogramRun &run : m_integrationService->getAllRuns())
        if (run.isSelected) {
            withRuns.insert(run.oilId);
            if (run.technique == QLatin1String("FID"))
                withFid.insert(run.oilId);
        }
    m_sampleList->blockSignals(true);
    m_sampleList->clear();
    for (const auto &oil : m_oilService->getAllOils()) {
        auto *item = new QListWidgetItem(oil->displayName() + (withRuns.contains(oil->id()) ? QString() : tr("  (sem cromatograma)")),
            m_sampleList);
        item->setData(Qt::UserRole, oil->id());
        item->setData(Qt::UserRole + 1, withRuns.contains(oil->id()));
        item->setData(Qt::UserRole + 2, withFid.contains(oil->id()));
        item->setToolTip(item->text());
        item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
        item->setCheckState(checked.contains(oil->id()) ? Qt::Checked : Qt::Unchecked);
    }
    m_sampleList->blockSignals(false);
    onGroupFilterChanged();
}

void ChromatogramsWidget::onGroupFilterChanged()
{
    const int groupId = m_groupFilter->currentData().toInt();
    QSet<int> members;
    for (const SampleGroup &g : m_groupService->getGroups())
        if (g.id == groupId)
            members = QSet<int>(g.oilIds.begin(), g.oilIds.end());
    const QString needle = m_searchEdit->text().trimmed();
    for (int i = 0; i < m_sampleList->count(); ++i) {
        QListWidgetItem *item = m_sampleList->item(i);
        const bool inGroup = groupId < 0 || members.contains(item->data(Qt::UserRole).toInt());
        const bool matches = needle.isEmpty() || item->text().contains(needle, Qt::CaseInsensitive);
        const bool hasRuns = item->data(Qt::UserRole + 1).toBool();
        item->setHidden(!inGroup || !matches || (m_onlyWithRuns->isChecked() && !hasRuns));
    }
    // Abre ja com uma amostra marcada (a primeira visivel), para a previa
    // nao nascer em branco - so na primeira carga com dados.
    int checkedCount = 0, visible = 0;
    QListWidgetItem *firstVisible = nullptr;
    for (int i = 0; i < m_sampleList->count(); ++i) {
        QListWidgetItem *item = m_sampleList->item(i);
        checkedCount += item->checkState() == Qt::Checked;
        if (!item->isHidden()) {
            ++visible;
            // Primeira com FID (o sinal inicial da aba e' o GC-FID).
            if (!firstVisible && item->data(Qt::UserRole + 2).toBool())
                firstVisible = item;
        }
    }
    if (!m_autoSelected && firstVisible && checkedCount == 0) {
        m_autoSelected = true;
        const QSignalBlocker blocker(m_sampleList);
        firstVisible->setCheckState(Qt::Checked);
        checkedCount = 1;
    }
    updatePreview();
}

void ChromatogramsWidget::onTraceChanged()
{
    const TraceOption o = traceOptions().value(m_traceCombo->currentIndex());
    m_startSpin->blockSignals(true);
    m_endSpin->blockSignals(true);
    m_startSpin->setValue(o.start);
    m_endSpin->setValue(o.end);
    m_startSpin->blockSignals(false);
    m_endSpin->blockSignals(false);
    updatePreview();
}

bool ChromatogramsWidget::photosMode() const
{
    return m_modeCombo->currentIndex() == 1;
}

GridOptions ChromatogramsWidget::options() const
{
    const TraceOption o = traceOptions().value(m_traceCombo->currentIndex());
    GridOptions options;
    options.channel = o.channel;
    options.start = m_startSpin->value();
    options.end = std::max(m_endSpin->value(), options.start + 0.1);
    // Menos amostras que colunas: usa so as colunas necessarias (uma amostra
    // ocupa a largura toda, em vez de um terco dela).
    int marked = 0;
    for (int i = 0; i < m_sampleList->count(); ++i)
        marked += m_sampleList->item(i)->checkState() == Qt::Checked;
    options.columns = std::max(1, std::min(m_columnsSpin->value(), marked));
    options.showPeaks = m_peaksCheck->isChecked();
    options.title = o.label;
    return options;
}

bool ChromatogramsWidget::overlayMode() const
{
    return m_modeCombo->currentIndex() >= 2;
}

OverlayOptions ChromatogramsWidget::overlayOptions() const
{
    const TraceOption o = traceOptions().value(m_traceCombo->currentIndex());
    OverlayOptions options;
    options.channel = o.channel;
    options.start = m_startSpin->value();
    options.end = std::max(m_endSpin->value(), options.start + 0.1);
    options.normalization = m_normCombo->currentData().toInt() == 1 ? OverlayOptions::Absolute : OverlayOptions::ToMaximum;
    options.stacked = m_modeCombo->currentIndex() == 3;
    options.title = o.label;
    return options;
}

// Cada modo mostra so os controles que valem para ele.
void ChromatogramsWidget::onModeChanged()
{
    const bool overlay = overlayMode();
    const bool photos = photosMode();
    for (QWidget *w : {static_cast<QWidget *>(m_columnsSpin)})
        if (auto *label = m_form->labelForField(w)) {
            label->setVisible(!overlay);
            w->setVisible(!overlay);
        }
    // Cascata ja separa os perfis; normalizacao absoluta so faz sentido sobreposta.
    const bool stacked = m_modeCombo->currentIndex() == 3;
    m_normCombo->setVisible(overlay && !stacked);
    if (auto *label = m_form->labelForField(m_normCombo))
        label->setVisible(overlay && !stacked);
    m_peaksCheck->setVisible(!overlay && !photos);
    updatePreview();
}

QVector<GridEntry> ChromatogramsWidget::buildEntries() const
{
    const TraceOption o = traceOptions().value(m_traceCombo->currentIndex());
    const QHash<int, SampleGroup> groups = m_groupService->groupByOil();
    QSet<QString> families;
    for (const auto &c : ProfileReference::msCompounds(o.fraction))
        if (c.ion == o.channel)
            families.insert(c.family);
    QVector<GridEntry> entries;
    for (int i = 0; i < m_sampleList->count(); ++i) {
        const QListWidgetItem *item = m_sampleList->item(i);
        if (item->checkState() != Qt::Checked)
            continue;
        const int oilId = item->data(Qt::UserRole).toInt();
        const auto oil = m_oilService->getOilById(oilId);
        GridEntry e;
        e.name = oil ? oil->name() : QString::number(oilId);
        e.color = groups.contains(oilId) && !groups.value(oilId).isReference ? QColor(groups.value(oilId).color) : QColor(Qt::black);
        if (photosMode()) {
            // Perfil do sinal escolhido (legenda "[F1 m/z 191] ..."); sem
            // perfis marcados, a primeira foto, como antes.
            const auto photo = SampleGroupService::photoForTrace(m_groupService->getPhotos(oilId),
                SampleGroupService::traceTag(o.technique, o.fraction, o.channel));
            if (photo) {
                e.photo.loadFromData(photo->image);
                e.wholePhoto = SampleGroupService::isTracePhoto(photo->caption);
            }
            entries.append(e);
            continue;
        }
        const QString key = QStringLiteral("%1|%2|%3").arg(oilId).arg(o.technique, o.fraction);
        if (!m_cache.contains(key))
            m_cache.insert(key, m_integrationService->selectedChromatogram(oilId, o.technique, o.fraction).value_or(Chromatogram()));
        e.chromatogram = m_cache.value(key);
        if (m_peaksCheck->isChecked() && !overlayMode())
            for (const CompoundMeasurement &m : m_geochemistryService->getCompounds(oilId, o.technique))
                if (m.area > 0 && m.startTime && m.endTime
                    && (o.technique == QLatin1String("FID") ? m.category != QLatin1String("UCM e resolvidos (FID)")
                                                            : families.contains(m.category)))
                    e.peaks.append({*m.startTime, *m.endTime});
        entries.append(e);
    }
    return entries;
}

void ChromatogramsWidget::updatePreview()
{
    if (m_countLabel) {
        int checkedCount = 0, visible = 0;
        for (int i = 0; i < m_sampleList->count(); ++i) {
            checkedCount += m_sampleList->item(i)->checkState() == Qt::Checked;
            visible += !m_sampleList->item(i)->isHidden();
        }
        m_countLabel->setText(tr("%1 marcadas · %2 visíveis").arg(checkedCount).arg(visible));
    }
    // A previa (GridPreview, ChromatogramsWidget.cpp) recalcula a altura e
    // redesenha no resizeEvent - mandado direto aqui.
    QResizeEvent event(m_preview->size(), m_preview->size());
    QCoreApplication::sendEvent(m_preview, &event);
}

void ChromatogramsWidget::onImportPhotos()
{
    const QString dir = QFileDialog::getExistingDirectory(this, tr("Pasta com as fotos das amostras"));
    if (dir.isEmpty())
        return;
    QHash<QString, int> byName;
    for (const auto &oil : m_oilService->getAllOils())
        byName.insert(oil->name().toUpper(), oil->id());
    int added = 0;
    QStringList unmatched;
    QDirIterator it(dir, {QStringLiteral("*.jpg"), QStringLiteral("*.jpeg"), QStringLiteral("*.png"),
                            QStringLiteral("*.JPG"), QStringLiteral("*.JPEG"), QStringLiteral("*.PNG")},
        QDir::Files, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        const QString path = it.next();
        const QString code = SampleNameNormalizer::code(QFileInfo(path).completeBaseName()).toUpper();
        const int oilId = byName.value(code, -1);
        if (oilId < 0 || !m_groupService->getPhotos(oilId, false).isEmpty()) {
            if (oilId < 0)
                unmatched << QFileInfo(path).fileName();
            continue;
        }
        added += m_groupService->addPhoto(oilId, path, QFileInfo(path).fileName());
    }
    QMessageBox::information(this, tr("Fotos"), tr("%1 foto(s) associada(s) às amostras pelo nome do arquivo.\n"
                                                  "%2 arquivo(s) sem amostra correspondente.")
                                                   .arg(added).arg(unmatched.size()));
    updatePreview();
}

void ChromatogramsWidget::onExport()
{
    const QVector<GridEntry> entries = buildEntries();
    if (entries.isEmpty()) {
        QMessageBox::information(this, tr("Exportar"), tr("Marque ao menos uma amostra."));
        return;
    }
    const bool photos = photosMode();
    const bool overlay = overlayMode();
    const GridOptions opt = options();
    const OverlayOptions overlayOpt = overlayOptions();
    const int columns = m_columnsSpin->value();
    const QSizeF size(900, overlay ? ChromatogramGridRenderer::overlayHeight(entries.size(), overlayOpt.stacked)
                                   : ChromatogramGridRenderer::suggestedHeight(entries.size(), columns, photos));
    const QString path = FigureExporter::exportWithDialog(this, photos ? QStringLiteral("fotos_amostras")
                                                                       : overlay ? QStringLiteral("cromatogramas_sobrepostos")
                                                                                 : QStringLiteral("cromatogramas"), size,
        [&](QPainter &painter, const QRectF &rect) {
            if (overlay)
                ChromatogramGridRenderer::paintOverlay(painter, rect, entries, overlayOpt);
            else if (photos)
                ChromatogramGridRenderer::paintPhotos(painter, rect, entries, columns, QString());
            else
                ChromatogramGridRenderer::paintChromatograms(painter, rect, entries, opt);
        });
    if (!path.isEmpty())
        QMessageBox::information(this, tr("Exportar"), tr("Figura salva em %1").arg(path));
}
