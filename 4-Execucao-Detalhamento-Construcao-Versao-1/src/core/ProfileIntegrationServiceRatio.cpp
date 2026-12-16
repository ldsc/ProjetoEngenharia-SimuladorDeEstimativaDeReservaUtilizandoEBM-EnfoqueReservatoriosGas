// Recalculo das razoes do catalogo e consultas sobre as injecoes de
// ProfileIntegrationService. Separado de ProfileIntegrationService.cpp so
// por tamanho de arquivo (convencoes do projeto: ~150 linhas).
#include "ProfileIntegrationService.h"
#include "SampleNameNormalizer.h"

#include "BiomarkerRatioCatalog.h"
#include "ChromatogramRunRepository.h"
#include "ChromatogramTrace.h"
#include "GeochemistryRepository.h"
#include "Oil.h"
#include "OilRatio.h"
#include "OilService.h"
#include "ProfileReference.h"

#include <QSet>

#include <algorithm>
#include <cmath>

namespace {
// Nome gravado no banco -> chave do catalogo (fracao + nome interno). Os
// do m/z 259 mantem o prefixo, como as colunas do script.
const QHash<QString, QPair<QString, QString>> &msKeys()
{
    static const QHash<QString, QPair<QString, QString>> kKeys = [] {
        QHash<QString, QPair<QString, QString>> keys;
        for (const auto &c : ProfileReference::msCompounds())
            keys.insert(c.storedName, {c.fraction, c.ion == 259 ? c.storedName : c.name});
        return keys;
    }();
    return kKeys;
}
}

int ProfileIntegrationService::recalculateRatios(int oilId)
{
    RatioInputs inputs;
    for (const auto &m : m_geochemistryRepository->getCompoundsByOil(oilId)) {
        if (m.source == QLatin1String("FID")) {
            inputs.set(QStringLiteral("FID"), m.compoundName, m.area);
        } else if (m.source == QLatin1String("MS") && msKeys().contains(m.compoundName)) {
            const auto key = msKeys().value(m.compoundName);
            inputs.set(key.first, key.second, m.area);
        }
    }
    if (inputs.isEmpty())
        return 0;
    RatioInputs relaxed = inputs;
    relaxed.setNdAsZero(true);
    const BiomarkerRatio *anthracene = BiomarkerRatioCatalog::find(QStringLiteral("Ant/(Ant+P)"));
    const bool refined = anthracene && anthracene->compute(inputs) > 0.05;

    QHash<QString, OilRatio> existing;
    for (const OilRatio &r : m_geochemistryRepository->getRatiosByOil(oilId))
        existing.insert(r.formula, r);
    int registered = 0;
    for (const BiomarkerRatio &def : BiomarkerRatioCatalog::ratios()) {
        const auto old = existing.constFind(def.name);
        if (old != existing.constEnd() && old->isManual)
            continue;  // valor digitado pelo usuario manda
        double value = def.compute(inputs);
        QString purpose = def.purpose;
        // Cru x refinado: um metilfenantreno n.d. deixa a soma (e a razao)
        // vazia, e o oleo combustivel some do grafico (T02GABZ0724: 1-MP
        // so em traco). So para amostra que ja mostra antraceno de
        // refinado (Ant/(Ant+P) > 0,05, sem soma com n.d.) entra a
        // estimativa com n.d. = 0, marcada no nome; no oleo cru a regra do
        // artigo fica como esta (a soma subestimada inflaria a razao).
        if (!std::isfinite(value) && refined && def.purpose == BiomarkerRatioCatalog::oilTypePurpose()) {
            value = def.compute(relaxed);
            if (!(value > 0))
                value = std::nan("");
            purpose += BiomarkerRatioCatalog::estimateSuffix();
        }
        if (!std::isfinite(value)) {
            if (old != existing.constEnd())
                m_geochemistryRepository->deleteRatio(old->id);  // reintegracao tirou a razao
            continue;
        }
        OilRatio ratio;
        ratio.oilId = oilId;
        ratio.name = purpose;
        ratio.formula = def.name;
        ratio.value = value;
        ratio.isManual = false;
        if (m_geochemistryRepository->saveRatio(ratio))
            ++registered;
    }
    return registered;
}

QString ProfileIntegrationService::refinedSignature(int oilId)
{
    double ant = std::nan(""), ma = std::nan("");
    for (const OilRatio &r : m_geochemistryRepository->getRatiosByOil(oilId)) {
        if (r.formula == QLatin1String("Ant/(Ant+P)"))
            ant = r.value;
        else if (r.formula == QStringLiteral("2-MA/ΣMP"))
            ma = r.value;
    }
    if (!(ant > 0.05 && ma > 0.04))
        return {};
    return QStringLiteral("Ant/(Ant+P) %1; 2-MA/ΣMP %2").arg(ant, 0, 'f', 2).arg(ma, 0, 'f', 2);
}

OilOriginClassifier::Suggestion ProfileIntegrationService::suggestOrigin(int oilId)
{
    // O nome da amostra manda quando diz o que ela e' (dosagem em ppm de
    // desemulsificante, extrato de rocha): o perfil de um blend com 500 ppm de
    // produto parece oleo cru ou derramado e enganaria o classificador.
    if (const auto oil = m_oilService->getOilById(oilId)) {
        const QString byName = SampleNameNormalizer::typeFromName(oil->name());
        if (!byName.isEmpty()) {
            OilOriginClassifier::Suggestion s;
            s.kind = byName == QLatin1String("Desemulsificante") ? OilOriginClassifier::Kind::Demulsifier
                                                                  : OilOriginClassifier::Kind::SourceRock;
            s.reasons << QObject::tr("o nome da amostra indica: %1").arg(byName);
            return s;
        }
    }
    return OilOriginClassifier::classify(m_geochemistryRepository->getRatiosByOil(oilId),
        m_geochemistryRepository->getCompoundsByOil(oilId));
}

QVector<ChromatogramRun> ProfileIntegrationService::getRuns(int oilId)
{
    return m_runRepository->getRunsByOil(oilId);
}

QVector<ChromatogramRun> ProfileIntegrationService::getAllRuns()
{
    return m_runRepository->getAllRuns();
}

std::optional<Chromatogram> ProfileIntegrationService::selectedChromatogram(int oilId, const QString &technique,
    const QString &fraction)
{
    for (const ChromatogramRun &run : m_runRepository->getRunsByOil(oilId, true))
        if (run.isSelected && run.technique == technique && (fraction.isEmpty() || run.fraction == fraction))
            return ChromatogramTrace::decode(run.trace);
    return std::nullopt;
}

QHash<int, QStringList> ProfileIntegrationService::operatorsByOil()
{
    QHash<int, QStringList> result;
    for (const ChromatogramRun &run : m_runRepository->getAllRuns())
        if (!run.operatorName.isEmpty() && !result[run.oilId].contains(run.operatorName))
            result[run.oilId].append(run.operatorName);
    for (QStringList &names : result)
        names.sort();
    return result;
}

QHash<int, int> ProfileIntegrationService::latestYearByOil()
{
    QHash<int, int> result;
    for (const ChromatogramRun &run : m_runRepository->getAllRuns())
        result[run.oilId] = std::max(result.value(run.oilId), run.analysisYear);
    return result;
}

QStringList ProfileIntegrationService::availableOperators()
{
    QSet<QString> names;
    for (const ChromatogramRun &run : m_runRepository->getAllRuns())
        if (!run.operatorName.isEmpty())
            names.insert(run.operatorName);
    QStringList list(names.begin(), names.end());
    list.sort(Qt::CaseInsensitive);
    return list;
}
