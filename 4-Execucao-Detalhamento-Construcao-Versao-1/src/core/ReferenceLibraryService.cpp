#include "ReferenceLibraryService.h"

#include "DatabaseManager.h"
#include "GeochemistryService.h"
#include "Oil.h"
#include "OilService.h"
#include "ReferenceLibrary.h"
#include "SampleGroupService.h"

#include <QFile>
#include <QSignalBlocker>
#include <QSqlDatabase>

#include <cmath>

namespace {
// Nome sem caixa nem acento - mesma regra de countryKey() (OilServiceQuery.cpp).
// A bacia entra no nome (ReferenceOil::name()), e o CSV ja trouxe "Reconcavo"
// sem acento: um oleo instalado com essa grafia tem de ser achado de novo, e
// nao duplicado, depois da correcao para a grafia com acento.
QString nameKey(const QString &value)
{
    const QString decomposed = value.simplified().normalized(QString::NormalizationForm_D);
    QString key;
    key.reserve(decomposed.size());
    for (const QChar ch : decomposed) {
        if (ch.category() != QChar::Mark_NonSpacing)
            key.append(ch);
    }
    return key.toCaseFolded();
}
}

ReferenceLibraryService::ReferenceLibraryService(OilService *oilService, GeochemistryService *geochemistryService,
    SampleGroupService *groupService)
    : m_oilService(oilService)
    , m_geochemistryService(geochemistryService)
    , m_groupService(groupService)
{
}

bool ReferenceLibraryService::isLibraryOil(const QString &oilName)
{
    return oilName.endsWith(QLatin1String("(Peters et al. 2005)"));
}

LibraryInstallSummary ReferenceLibraryService::install()
{
    return run(true);
}

LibraryInstallSummary ReferenceLibraryService::ensureInstalled()
{
    return run(false);
}

bool ReferenceLibraryService::isCurrent(const ReferenceOil &ref, const Oil &oil)
{
    auto same = [](std::optional<double> a, std::optional<double> b) {
        return a.has_value() == b.has_value() && (!a || std::abs(*a - *b) < 1e-9);
    };
    if (oil.name() != ref.name() || oil.country() != ref.country || oil.basin() != ref.basin
        || oil.formation() != ref.formation || oil.type() != ref.type || !same(oil.apiGravity(), ref.api)
        || (ref.depth && !same(oil.depth(), ref.depth))
        || (ref.latitude && ref.longitude
            && (std::abs(oil.latitude() - *ref.latitude) > 1e-9 || std::abs(oil.longitude() - *ref.longitude) > 1e-9)))
        return false;
    QHash<QString, double> stored;
    for (const OilRatio &r : m_geochemistryService->getRatios(oil.id()))
        if (r.isManual && r.name == ref.purpose())
            stored.insert(r.formula, r.value);
    QHash<QString, double> expected = ref.ratios;
    expected.insert(ref.properties);
    if (stored.size() != expected.size())
        return false;
    for (auto it = expected.constBegin(); it != expected.constEnd(); ++it)
        if (!stored.contains(it.key()) || std::abs(stored.value(it.key()) - it.value()) > 1e-9)
            return false;
    if (m_groupService) {
        QStringList captions, wanted;
        for (const OilPhoto &photo : m_groupService->getPhotos(oil.id(), false))
            if (isLibraryPhoto(photo.caption))
                captions << photo.caption;
        for (const ReferenceProfile &profile : ref.profiles)
            wanted << profile.caption;
        captions.sort();
        wanted.sort();
        if (captions != wanted)
            return false;
    }
    return true;
}

bool ReferenceLibraryService::isLibraryPhoto(const QString &caption)
{
    return caption.contains(QLatin1String("Biomarker Guide")) && SampleGroupService::isTracePhoto(caption);
}

LibraryInstallSummary ReferenceLibraryService::run(bool force)
{
    LibraryInstallSummary summary;
    // Uma transacao so: banco novo grava os 118 oleos (razoes e perfis) num
    // commit, sem espera perceptivel ao abrir.
    QSqlDatabase db = DatabaseManager::instance().getDatabase();
    const bool ownTransaction = db.transaction();
    {
        const QSignalBlocker blocker(m_oilService);
        const auto existing = m_oilService->getAllOils();
        for (const ReferenceOil &ref : ReferenceLibrary::oils()) {
            std::shared_ptr<Oil> found;
            for (const auto &oil : existing)
                if (nameKey(oil->name()) == nameKey(ref.name())
                    || (!ref.legacyName.isEmpty() && oil->name() == ref.legacyName
                        && oil->formation() == ref.legacyFormation))
                    found = oil;
            if (!force && found && isCurrent(ref, *found))
                continue;
            Oil oil = found ? *found : Oil();
            oil.setName(ref.name());
            oil.setCountry(ref.country);
            oil.setBasin(ref.basin);
            oil.setFormation(ref.formation);
            oil.setType(ref.type);
            if (!found)
                oil.setStatus(ref.status);
            if (ref.depth)
                oil.setDepth(ref.depth);
            if (ref.latitude && ref.longitude) {
                oil.setLatitude(*ref.latitude);
                oil.setLongitude(*ref.longitude);
            }
            oil.setApiGravity(ref.api);
            const bool ok = found ? m_oilService->updateOil(oil) : m_oilService->addOil(oil);
            if (!ok) {
                summary.errors << QStringLiteral("%1: %2").arg(ref.name(), m_oilService->lastError());
                continue;
            }
            found ? ++summary.updated : ++summary.created;
            for (const OilRatio &old : m_geochemistryService->getRatios(oil.id()))
                if (old.isManual)
                    m_geochemistryService->deleteRatio(old.id);
            auto save = [&](const QHash<QString, double> &values) {
                for (auto it = values.constBegin(); it != values.constEnd(); ++it) {
                    if (m_geochemistryService->registerManualRatio(oil.id(), ref.purpose(), it.key(),
                            it.value()))
                        ++summary.ratios;
                    else
                        summary.errors << QStringLiteral("%1 %2: %3")
                                              .arg(ref.name(), it.key(), m_geochemistryService->lastError());
                }
            };
            save(ref.ratios);
            save(ref.properties);
            if (m_groupService) {
                for (const OilPhoto &old : m_groupService->getPhotos(oil.id(), false))
                    if (isLibraryPhoto(old.caption))
                        m_groupService->deletePhoto(old.id);
                for (const ReferenceProfile &profile : ref.profiles) {
                    QFile file(profile.resource);
                    if (file.open(QIODevice::ReadOnly)
                        && m_groupService->addPhotoData(oil.id(), file.readAll(), profile.caption))
                        ++summary.profiles;
                    else
                        summary.errors << QStringLiteral("%1 %2: %3")
                                              .arg(ref.name(), profile.trace, m_groupService->lastError());
                }
            }
        }
    }
    if (ownTransaction)
        db.commit();
    if (force || summary.created + summary.updated > 0) {
        m_oilService->refreshCache();
        emit m_oilService->oilsChanged();
    }
    return summary;
}
