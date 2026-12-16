#include "SampleTraceView.h"

#include "ChromatogramsWidget.h"
#include "CompoundMeasurement.h"
#include "GeochemistryService.h"
#include "ProfileIntegrationService.h"
#include "ProfileReference.h"
#include "SampleGroupService.h"

#include <QPainter>
#include <QSet>

SampleTraceView::SampleTraceView(ProfileIntegrationService *integrationService,
    GeochemistryService *geochemistryService, SampleGroupService *groupService, QWidget *parent)
    : QWidget(parent)
    , m_integrationService(integrationService)
    , m_geochemistryService(geochemistryService)
    , m_groupService(groupService)
{
    setMinimumHeight(260);
}

void SampleTraceView::display(int oilId, int traceIndex, bool peaks)
{
    const auto option = ChromatogramsWidget::traceOptions().value(traceIndex);
    m_entry = GridEntry();
    m_message.clear();
    m_options.channel = option.channel;
    m_options.start = option.start;
    m_options.end = option.end;
    m_options.columns = 1;
    m_options.showPeaks = peaks;
    m_options.title = option.label;
    if (oilId < 0) {
        m_message = tr("Salve a ficha para anexar cromatogramas.");
        update();
        return;
    }
    if (const auto chromatogram = m_integrationService->selectedChromatogram(oilId, option.technique, option.fraction);
        chromatogram && chromatogram->channels.contains(option.channel)) {
        m_entry.chromatogram = *chromatogram;
        QSet<QString> families;
        for (const auto &c : ProfileReference::msCompounds(option.fraction))
            if (c.ion == option.channel)
                families.insert(c.family);
        if (peaks)
            for (const CompoundMeasurement &m : m_geochemistryService->getCompounds(oilId, option.technique))
                if (m.area > 0 && m.startTime && m.endTime
                    && (option.technique == QLatin1String("FID") ? m.category != QLatin1String("UCM e resolvidos (FID)")
                                                                : families.contains(m.category)))
                    m_entry.peaks.append({*m.startTime, *m.endTime});
    } else if (const auto photo = SampleGroupService::photoForTrace(m_groupService->getPhotos(oilId),
                   SampleGroupService::traceTag(option.technique, option.fraction, option.channel));
               photo && SampleGroupService::isTracePhoto(photo->caption)) {
        m_entry.photo.loadFromData(photo->image);
        m_entry.wholePhoto = true;
        m_entry.name = photo->caption;
    } else {
        m_message = tr("Sem cromatograma nem perfil deste sinal. Use \"Anexar cromatogramas...\".");
    }
    update();
}

void SampleTraceView::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.fillRect(rect(), Qt::white);
    if (!m_message.isEmpty()) {
        painter.setPen(QColor(120, 120, 120));
        painter.drawText(rect(), Qt::AlignCenter | Qt::TextWordWrap, m_message);
    } else if (!m_entry.photo.isNull()) {
        ChromatogramGridRenderer::paintPhotos(painter, QRectF(rect()), {m_entry}, 1, m_options.title);
    } else {
        ChromatogramGridRenderer::paintChromatograms(painter, QRectF(rect()), {m_entry}, m_options);
    }
}
