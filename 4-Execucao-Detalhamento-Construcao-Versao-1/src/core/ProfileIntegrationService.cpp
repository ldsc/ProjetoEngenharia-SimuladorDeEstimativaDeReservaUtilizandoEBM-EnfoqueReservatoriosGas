#include "ProfileIntegrationService.h"

#include "ChromatogramRunRepository.h"
#include "CompoundMeasurement.h"
#include "GeochemistryRepository.h"
#include "Oil.h"
#include "OilService.h"
#include "ProfileReference.h"
#include "SampleNameNormalizer.h"

#include <QSet>
#include <QSignalBlocker>

ProfileIntegrationService::ProfileIntegrationService(OilService *oilService,
    GeochemistryRepository *geochemistryRepository, ChromatogramRunRepository *runRepository)
    : m_oilService(oilService)
    , m_geochemistryRepository(geochemistryRepository)
    , m_runRepository(runRepository)
{
}

int ProfileIntegrationService::findOrCreateOil(const QString &code, bool &created)
{
    created = false;
    for (const auto &oil : m_oilService->getAllOils())
        if (oil->name().compare(code, Qt::CaseInsensitive) == 0)
            return oil->id();
    Oil oil;
    oil.setName(code);
    oil.setType(SampleNameNormalizer::suggestedType(code));
    oil.setStatus(Oil::pendingStatus());
    const QString basin = SampleNameNormalizer::basinForCode(code);
    if (!basin.isEmpty()) {
        oil.setBasin(basin);
        oil.setCountry(QStringLiteral("Brazil"));
    }
    if (!m_oilService->addOil(oil)) {
        m_lastError = m_oilService->lastError();
        return -1;
    }
    created = true;
    return oil.id();
}

bool ProfileIntegrationService::storeCompounds(int oilId, const ImportedRun &imported)
{
    const bool fid = imported.run.technique == QLatin1String("FID");
    QSet<QString> families;
    if (fid) {
        for (const auto &peak : ProfileReference::fidPeaks())
            families.insert(ProfileReference::fidFamily(peak.name));
        families.insert(ProfileReference::fidFamily(QStringLiteral("RES")));
    } else {
        for (const auto &c : ProfileReference::msCompounds(imported.run.fraction))
            families.insert(c.family);
    }
    if (!m_geochemistryRepository->deleteCompoundsByCategory(oilId, imported.run.technique, families.values())) {
        m_lastError = m_geochemistryRepository->lastError();
        return false;
    }
    for (const IntegratedCompound &c : imported.result.compounds) {
        if (c.status == IntegratedCompound::NotIdentified)
            continue;
        CompoundMeasurement m;
        m.oilId = oilId;
        m.compoundName = c.storedName;
        m.category = c.family;
        m.source = imported.run.technique;
        m.area = c.status == IntegratedCompound::Quantified ? c.peak.area : 0.0;
        if (c.hasPeak && c.status == IntegratedCompound::Quantified) {
            if (c.peak.rt > 0)
                m.retentionTime = c.peak.rt;
            m.startTime = c.peak.start;
            m.endTime = c.peak.end;
            m.width = c.peak.end - c.peak.start;
        }
        if (!m_geochemistryRepository->saveCompound(m)) {
            m_lastError = m_geochemistryRepository->lastError();
            return false;
        }
    }
    return true;
}

void ProfileIntegrationService::flagRefined(int oilId, bool created, ImportSummary &summary)
{
    const QString signature = refinedSignature(oilId);
    const auto oil = m_oilService->getOilById(oilId);
    if (signature.isEmpty() || !oil || oil->type() == QStringLiteral("Combustível"))
        return;
    if (created) {
        Oil edited = *oil;
        edited.setType(QStringLiteral("Combustível"));
        m_oilService->updateOil(edited);
    }
    summary.warnings << QStringLiteral("%1: perfil de óleo refinado/combustível (%2) - %3").arg(oil->name(), signature,
        created ? QStringLiteral("cadastrada como Combustível") : QStringLiteral("tipo cadastrado: %1").arg(oil->type()));
}

// Amostra NOVA que ficaria "Outro" (codigo fora das convencoes do LabGeo -
// colecao de outros alunos) ganha o tipo sugerido pelos dados; indeterminada
// continua "Outro". Amostra que ja existia nunca muda de tipo aqui.
void ProfileIntegrationService::suggestTypeForNew(int oilId, bool created, ImportSummary &summary)
{
    const auto oil = m_oilService->getOilById(oilId);
    if (!created || !oil)
        return;
    const QString byName = SampleNameNormalizer::typeFromName(oil->name());
    if (oil->type() != QLatin1String("Outro") && byName.isEmpty())
        return;
    if (SampleNameNormalizer::isAnalyticalStandard(oil->name()))
        return;
    const QString type = suggestOrigin(oilId).oilType();
    if (type.isEmpty())
        return;
    Oil edited = *oil;
    edited.setType(type);
    m_oilService->updateOil(edited);
    summary.typesSuggested[type]++;
}

// Amostras novas com razoes de biomarcadores (GC-MS integrado): as mais
// parecidas do banco inteiro (inclui os oleos de referencia) e a origem
// compativel, pelo mesmo metodo da busca de origem. So informa - nao muda
// tipo nem bacia da amostra.
void ProfileIntegrationService::describeSimilarities(ImportSummary &summary)
{
    if (!m_describeSimilar || summary.createdOilIds.isEmpty())
        return;
    QHash<int, QString> byNeighbors;
    summary.similarities = m_describeSimilar(summary.createdOilIds, byNeighbors);
    // Amostra nova que o perfil e o nome deixaram "Outro" ganha o tipo em que
    // as mais parecidas do banco concordam (sugestao, o usuario corrige na
    // Biblioteca).
    const QSignalBlocker blocker(m_oilService);
    for (auto it = byNeighbors.constBegin(); it != byNeighbors.constEnd(); ++it) {
        const auto oil = m_oilService->getOilById(it.key());
        if (!oil || oil->type() != QLatin1String("Outro")
            || SampleNameNormalizer::isAnalyticalStandard(oil->name()))
            continue;
        Oil edited = *oil;
        edited.setType(it.value());
        if (m_oilService->updateOil(edited))
            summary.typesSuggested[it.value() + QStringLiteral(" (vizinhos)")]++;
    }
}

bool ProfileIntegrationService::persist(const ImportReport &report, ImportSummary &summary,
    const std::function<void(int, int)> &progress)
{
    if (!m_runRepository->beginBatch()) {
        m_lastError = QStringLiteral("não foi possível iniciar a transação");
        return false;
    }
    bool ok = true;
    {
        const QSignalBlocker blocker(m_oilService);
        for (int i = 0; ok && i < report.samples.size(); ++i) {
            const ImportedSample &sample = report.samples.at(i);
            if (progress)
                progress(i, report.samples.size());
            bool created = false;
            const int oilId = findOrCreateOil(sample.code, created);
            if (oilId < 0) {
                summary.warnings << QStringLiteral("%1: %2").arg(sample.code, m_lastError);
                continue;
            }
            created ? ++summary.samplesCreated : ++summary.samplesUpdated;
            for (ImportedRun imported : sample.runs) {
                imported.run.oilId = oilId;
                if (imported.integrated) {
                    imported.run.integratedAt = QDateTime::currentDateTime();
                    ok = m_runRepository->clearSelection(oilId, imported.run.technique, imported.run.fraction)
                        && storeCompounds(oilId, imported);
                    ++summary.runsIntegrated;
                    for (const QString &w : imported.result.warnings)
                        summary.warnings << QStringLiteral("%1 (%2 %3): %4").arg(sample.code, imported.run.technique,
                                                                                  imported.run.fraction, w);
                } else {
                    imported.run.isSelected = false;
                    imported.run.trace.clear();
                }
                ok = ok && m_runRepository->saveRun(imported.run);
                if (!ok && m_lastError.isEmpty())
                    m_lastError = m_runRepository->lastError();
                ++summary.runsRegistered;
            }
            if (ok) {
                summary.ratiosRegistered += recalculateRatios(oilId);
                flagRefined(oilId, created, summary);
                suggestTypeForNew(oilId, created, summary);
                if (created)
                    summary.createdOilIds << oilId;
            }
        }
    }
    if (!ok) {
        m_runRepository->rollbackBatch();
        m_oilService->refreshCache();
        return false;
    }
    ok = m_runRepository->commitBatch();
    m_oilService->refreshCache();
    if (ok)
        describeSimilarities(summary);
    emit m_oilService->oilsChanged();
    return ok;
}
