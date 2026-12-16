#include "GeochemistryService.h"
#include "GeochemistryRepository.h"
#include "NumberParser.h"
#include "Oil.h"
#include "OilRepository.h"
#include "OilService.h"

#include <QCoreApplication>
#include <QFile>

#include <cmath>
#include <memory>

GeochemistryService::GeochemistryService(GeochemistryRepository *repository, OilRepository *oilRepository,
    OilService *oilService)
    : m_repository(repository)
    , m_oilRepository(oilRepository)
    , m_oilService(oilService)
{
}

bool GeochemistryService::addCompound(int oilId, const QString &compoundName, const QString &category,
    const QString &source, double area)
{
    CompoundMeasurement measurement;
    measurement.oilId = oilId;
    measurement.compoundName = compoundName;
    measurement.category = category;
    measurement.source = source;
    measurement.area = area;
    return addCompoundMeasurement(measurement);
}

bool GeochemistryService::addCompoundMeasurement(CompoundMeasurement &measurement)
{
    if (measurement.compoundName.trimmed().isEmpty()) {
        m_lastError = QCoreApplication::translate("GeochemistryService", "Nome do composto não pode ser vazio.");
        return false;
    }

    if (!m_repository->saveCompound(measurement)) {
        m_lastError = m_repository->lastError();
        return false;
    }

    m_lastError.clear();
    return true;
}

int GeochemistryService::importCompounds(int oilId, const QString &source, const QString &dados)
{
    int imported = 0;
    const QStringList lines = dados.split(QLatin1Char('\n'), Qt::SkipEmptyParts);

    for (const QString &rawLine : lines) {
        const QString line = rawLine.trimmed();
        if (line.isEmpty())
            continue;

        const QStringList fields = line.split(QLatin1Char('\t'));
        if (fields.size() < 2)
            continue;

        const QString compoundName = fields.at(0).trimmed();
        bool areaOk = false;
        const double area = NumberParser::parseDouble(fields.at(1), areaOk);
        if (compoundName.isEmpty() || !areaOk)
            continue;

        CompoundMeasurement measurement;
        measurement.oilId = oilId;
        measurement.compoundName = compoundName;
        measurement.source = source;
        measurement.area = area;

        if (fields.size() >= 3) {
            bool retentionOk = false;
            const double retentionTime = NumberParser::parseDouble(fields.at(2), retentionOk);
            if (retentionOk)
                measurement.retentionTime = retentionTime;
        }

        if (m_repository->saveCompound(measurement))
            ++imported;
    }

    m_lastError = m_repository->lastError();
    return imported;
}

bool GeochemistryService::updateCompoundArea(int compoundId, double area)
{
    if (!std::isfinite(area) || area < 0) {
        m_lastError = QCoreApplication::translate("GeochemistryService", "Área inválida.");
        return false;
    }
    if (!m_repository->updateCompoundArea(compoundId, area)) {
        m_lastError = m_repository->lastError();
        return false;
    }
    m_lastError.clear();
    return true;
}

QVector<CompoundMeasurement> GeochemistryService::getCompounds(int oilId, const QString &source)
{
    const QVector<CompoundMeasurement> all = m_repository->getCompoundsByOil(oilId);
    if (source.isEmpty())
        return all;

    QVector<CompoundMeasurement> filtered;
    for (const auto &compound : all) {
        if (compound.source.compare(source, Qt::CaseInsensitive) == 0)
            filtered.append(compound);
    }
    return filtered;
}

bool GeochemistryService::setFidImage(int oilId, const QString &path)
{
    return setOilImage(oilId, path, true);
}

bool GeochemistryService::setMsImage(int oilId, const QString &path)
{
    return setOilImage(oilId, path, false);
}

bool GeochemistryService::setOilImage(int oilId, const QString &path, bool isFid)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        m_lastError = QCoreApplication::translate("GeochemistryService",
            "Não foi possível abrir a imagem: %1").arg(path);
        return false;
    }
    const QByteArray bytes = file.readAll();
    file.close();

    const std::unique_ptr<Oil> oil(m_oilRepository->getOilById(oilId));
    if (!oil) {
        m_lastError = QCoreApplication::translate("GeochemistryService",
            "Amostra #%1 não encontrada.").arg(oilId);
        return false;
    }

    if (isFid)
        oil->setFidImage(bytes);
    else
        oil->setMsImage(bytes);

    if (!m_oilRepository->updateOil(*oil)) {
        m_lastError = m_oilRepository->lastError();
        return false;
    }

    // Gravou por fora do OilService: atualiza a entrada do cache, senao a
    // Biblioteca editaria a amostra com a imagem antiga e apagaria esta.
    // Se a releitura pontual falhar, recarrega o cache inteiro - a imagem ja
    // esta no banco, o que nao pode e' o cache ficar desatualizado.
    if (!m_oilService->reloadOil(oilId))
        m_oilService->refreshCache();

    m_lastError.clear();
    return true;
}
