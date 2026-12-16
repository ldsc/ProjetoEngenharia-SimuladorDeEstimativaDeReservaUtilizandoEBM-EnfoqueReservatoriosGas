// Salvar/anexar imagens de GeochemistryTableWidget. Separado de
// GeochemistryTableWidget.cpp/Paste.cpp so por tamanho de arquivo
// (convencoes do projeto: ~150 linhas) - mesma classe, so a metade "persistir" isolada
// do resto (mesmo padrao de ExportServicePdf.cpp/OilRepositoryMapping.cpp).
#include "GeochemistryTableWidget.h"

#include "CompoundMeasurement.h"
#include "GeochemistryService.h"
#include "NumberParser.h"

#include <QComboBox>
#include <QFileDialog>
#include <QLabel>
#include <QLineEdit>
#include <QTableWidget>

void GeochemistryTableWidget::onSaveClicked()
{
    const int oilId = currentOilId();
    if (oilId < 0) {
        m_statusLabel->setText(tr("Selecione uma amostra."));
        return;
    }

    const QString source = m_sourceCombo->currentText();
    const QString category = m_categoryEdit->text().trimmed();

    int saved = 0;
    int skipped = 0;
    int updated = 0;

    for (int row = 0; row < m_table->rowCount(); ++row) {
        auto *nameItem = m_table->item(row, ColumnCompound);
        const QString compoundName = nameItem ? nameItem->text().trimmed() : QString();
        if (compoundName.isEmpty()) {
            // Linha colada sem identificacao - ignorada, nao vira registro.
            ++skipped;
            continue;
        }

        // Ja tem id (veio do banco ou ja foi salva nesta sessao): nao
        // reenvia (duplicaria). So a AREA pode ser corrigida - ex.: pico que
        // a importacao automatica deixou n.d. e o usuario integrou a mao;
        // o texto original da celula fica no UserRole da propria celula.
        const QVariant existingId = nameItem->data(Qt::UserRole);
        if (existingId.isValid() && existingId.toInt() > 0) {
            const QTableWidgetItem *areaItem = m_table->item(row, ColumnArea);
            if (areaItem && areaItem->text() != areaItem->data(Qt::UserRole).toString()) {
                const auto area = cellToDouble(row, ColumnArea);
                if (area && m_geochemistryService->updateCompoundArea(existingId.toInt(), *area))
                    ++updated;
            }
            continue;
        }

        CompoundMeasurement measurement;
        measurement.oilId = oilId;
        measurement.compoundName = compoundName;
        measurement.category = category;
        measurement.source = source;
        measurement.area = cellToDouble(row, ColumnArea).value_or(0.0);
        measurement.retentionTime = cellToDouble(row, ColumnRetentionTime);
        measurement.peakNumber = cellToInt(row, ColumnPeakNumber);
        measurement.width = cellToDouble(row, ColumnWidth);
        measurement.startTime = cellToDouble(row, ColumnStartTime);
        measurement.endTime = cellToDouble(row, ColumnEndTime);

        if (!m_geochemistryService->addCompoundMeasurement(measurement)) {
            m_statusLabel->setText(
                tr("Erro ao salvar \"%1\": %2").arg(compoundName, m_geochemistryService->lastError()));
            return;
        }

        nameItem->setData(Qt::UserRole, measurement.id);
        ++saved;
    }

    m_statusLabel->setText(
        tr("%1 composto(s) salvo(s); %2 área(s) corrigida(s); %3 linha(s) sem composto ignorada(s).")
            .arg(saved).arg(updated).arg(skipped));
    if (updated > 0)
        reloadCompounds();
}

void GeochemistryTableWidget::onAttachFidImage()
{
    attachImage(true);
}

void GeochemistryTableWidget::onAttachMsImage()
{
    attachImage(false);
}

void GeochemistryTableWidget::attachImage(bool isFid)
{
    const int oilId = currentOilId();
    if (oilId < 0) {
        m_statusLabel->setText(tr("Selecione uma amostra."));
        return;
    }

    const QString path = QFileDialog::getOpenFileName(this,
        isFid ? tr("Selecionar imagem FID") : tr("Selecionar imagem MS"),
        QString(), tr("Imagens (*.png *.jpg *.jpeg *.bmp)"));
    if (path.isEmpty())
        return;

    const bool ok = isFid ? m_geochemistryService->setFidImage(oilId, path)
                           : m_geochemistryService->setMsImage(oilId, path);
    m_statusLabel->setText(ok
        ? tr("Imagem %1 anexada.").arg(isFid ? tr("FID") : tr("MS"))
        : tr("Erro ao anexar imagem: %1").arg(m_geochemistryService->lastError()));
}

std::optional<double> GeochemistryTableWidget::cellToDouble(int row, int column) const
{
    const auto *item = m_table->item(row, column);
    if (!item || item->text().trimmed().isEmpty())
        return std::nullopt;

    bool ok = false;
    const double value = NumberParser::parseDouble(item->text(), ok);
    return ok ? std::optional<double>(value) : std::nullopt;
}

std::optional<int> GeochemistryTableWidget::cellToInt(int row, int column) const
{
    const auto *item = m_table->item(row, column);
    if (!item || item->text().trimmed().isEmpty())
        return std::nullopt;

    bool ok = false;
    const int value = item->text().trimmed().toInt(&ok);
    return ok ? std::optional<int>(value) : std::nullopt;
}
