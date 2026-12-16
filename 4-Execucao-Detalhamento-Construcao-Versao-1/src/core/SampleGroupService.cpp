#include "SampleGroupService.h"

#include "SampleGroupRepository.h"

#include <QRegularExpression>
#include <QCoreApplication>
#include <QFile>
#include <QFileInfo>
#include <QBuffer>
#include <QHash>
#include <QImage>

#include <algorithm>

SampleGroupService::SampleGroupService(SampleGroupRepository *repository)
    : m_repository(repository)
{
}

QVector<SampleGroup> SampleGroupService::getGroups()
{
    return m_repository->getAllGroups();
}

bool SampleGroupService::saveGroup(SampleGroup &group)
{
    if (group.name.trimmed().isEmpty()) {
        m_lastError = QCoreApplication::translate("SampleGroupService", "O grupo precisa de um nome.");
        return false;
    }
    if (group.color.isEmpty())  // color e' NOT NULL no banco: grupo sem cor ganha a da paleta
        group.color = defaultColor(group.position).name();
    for (const SampleGroup &other : getGroups())
        if (other.id != group.id && other.name.compare(group.name.trimmed(), Qt::CaseInsensitive) == 0) {
            m_lastError = QCoreApplication::translate("SampleGroupService", "Já existe um grupo chamado \"%1\".")
                              .arg(other.name);
            return false;
        }
    if (!m_repository->saveGroup(group)) {
        m_lastError = m_repository->lastError();
        return false;
    }
    m_lastError.clear();
    return true;
}

bool SampleGroupService::deleteGroup(int id)
{
    return m_repository->deleteGroup(id);
}

QColor SampleGroupService::defaultColor(int index)
{
    static const QVector<QColor> kPalette = {QColor(0x2C, 0xA0, 0x2C), QColor(0x1F, 0x77, 0xB4),
        QColor(0xD6, 0x27, 0x28), QColor(0xFF, 0x7F, 0x0E), QColor(0x94, 0x67, 0xBD), QColor(0x8C, 0x56, 0x4B),
        QColor(0xE3, 0x77, 0xC2), QColor(0x17, 0xBE, 0xCF), QColor(0xBC, 0xBD, 0x22)};
    return kPalette.at(index % kPalette.size());
}

QHash<int, SampleGroup> SampleGroupService::groupByOil()
{
    QHash<int, SampleGroup> result;
    for (const SampleGroup &g : getGroups())
        for (int oilId : g.oilIds)
            if (!result.contains(oilId))
                result.insert(oilId, g);
    return result;
}

bool SampleGroupService::addPhoto(int oilId, const QString &path, const QString &caption)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        m_lastError = QCoreApplication::translate("SampleGroupService", "Não foi possível abrir %1.").arg(path);
        return false;
    }
    // Foto da camera (~2-5 MB) reduzida para 1600 px no lado maior, JPEG 85:
    // sobra para as grades de figura e o .db nao incha (58 fotos originais
    // = ~110 MB; reduzidas, ~10 MB).
    OilPhoto photo;
    photo.oilId = oilId;
    const QByteArray original = file.readAll();
    QImage image;
    if (image.loadFromData(original)) {
        if (std::max(image.width(), image.height()) > 1600)
            image = image.scaled(1600, 1600, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        QBuffer buffer(&photo.image);
        buffer.open(QIODevice::WriteOnly);
        image.save(&buffer, "JPEG", 85);
    } else {
        photo.image = original;
    }
    photo.caption = caption.isEmpty() ? QFileInfo(path).completeBaseName() : caption;
    if (!m_repository->savePhoto(photo)) {
        m_lastError = m_repository->lastError();
        return false;
    }
    return true;
}

bool SampleGroupService::addPhotoData(int oilId, const QByteArray &image, const QString &caption)
{
    OilPhoto photo;
    photo.oilId = oilId;
    photo.image = image;
    photo.caption = caption;
    if (!m_repository->savePhoto(photo)) {
        m_lastError = m_repository->lastError();
        return false;
    }
    return true;
}

QVector<OilPhoto> SampleGroupService::getPhotos(int oilId, bool withImage)
{
    return m_repository->getPhotosByOil(oilId, withImage);
}

bool SampleGroupService::deletePhoto(int id)
{
    return m_repository->deletePhoto(id);
}

QString SampleGroupService::traceTag(const QString &technique, const QString &fraction, int channel)
{
    if (technique == QLatin1String("FID"))
        return QStringLiteral("[FID]");
    return QStringLiteral("[%1 m/z %2]").arg(fraction).arg(channel);
}

bool SampleGroupService::isTracePhoto(const QString &caption)
{
    static const QRegularExpression kTag(QStringLiteral("^\\[(FID|F\\d m/z \\d+)\\]"));
    return kTag.match(caption).hasMatch();
}

std::optional<OilPhoto> SampleGroupService::photoForTrace(const QVector<OilPhoto> &photos, const QString &tag)
{
    bool tagged = false;
    for (const OilPhoto &photo : photos) {
        if (photo.caption.startsWith(tag))
            return photo;
        tagged = tagged || isTracePhoto(photo.caption);
    }
    if (tagged || photos.isEmpty())
        return std::nullopt;
    return photos.first();
}
