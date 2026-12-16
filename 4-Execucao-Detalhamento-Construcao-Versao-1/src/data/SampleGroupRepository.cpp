#include "SampleGroupRepository.h"

#include "DatabaseManager.h"

#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

bool SampleGroupRepository::saveGroup(SampleGroup &group)
{
    QSqlDatabase db = DatabaseManager::instance().getDatabase();
    const bool ownTransaction = db.transaction();
    QSqlQuery query(db);
    if (group.id < 0) {
        query.prepare(QStringLiteral("INSERT INTO sample_groups (name, color, is_reference, position) "
                                     "VALUES (:name, :color, :ref, :pos)"));
    } else {
        query.prepare(QStringLiteral("UPDATE sample_groups SET name = :name, color = :color, is_reference = :ref, "
                                     "position = :pos WHERE id = :id"));
        query.bindValue(QStringLiteral(":id"), group.id);
    }
    query.bindValue(QStringLiteral(":name"), group.name);
    query.bindValue(QStringLiteral(":color"), group.color);
    query.bindValue(QStringLiteral(":ref"), group.isReference ? 1 : 0);
    query.bindValue(QStringLiteral(":pos"), group.position);
    bool ok = execChecked(query);
    if (ok && group.id < 0)
        group.id = query.lastInsertId().toInt();

    QSqlQuery clear(db);
    clear.prepare(QStringLiteral("DELETE FROM sample_group_members WHERE group_id = :id"));
    clear.bindValue(QStringLiteral(":id"), group.id);
    ok = ok && execChecked(clear);
    for (int oilId : group.oilIds) {
        if (!ok)
            break;
        QSqlQuery member(db);
        member.prepare(QStringLiteral("INSERT OR IGNORE INTO sample_group_members (group_id, oil_id) VALUES (:g, :o)"));
        member.bindValue(QStringLiteral(":g"), group.id);
        member.bindValue(QStringLiteral(":o"), oilId);
        ok = execChecked(member);
    }
    if (ownTransaction)
        ok ? db.commit() : db.rollback();
    return ok;
}

QVector<SampleGroup> SampleGroupRepository::getAllGroups()
{
    QVector<SampleGroup> groups;
    QSqlQuery query(DatabaseManager::instance().getDatabase());
    query.prepare(QStringLiteral("SELECT id, name, color, is_reference, position FROM sample_groups "
                                 "ORDER BY position, name"));
    if (!execChecked(query))
        return groups;
    while (query.next())
        groups.append({query.value(0).toInt(), query.value(1).toString(), query.value(2).toString(),
            query.value(3).toInt() != 0, query.value(4).toInt(), {}});
    QSqlQuery members(DatabaseManager::instance().getDatabase());
    members.prepare(QStringLiteral("SELECT group_id, oil_id FROM sample_group_members ORDER BY oil_id"));
    if (!execChecked(members))
        return groups;
    while (members.next())
        for (SampleGroup &g : groups)
            if (g.id == members.value(0).toInt())
                g.oilIds.append(members.value(1).toInt());
    return groups;
}

bool SampleGroupRepository::deleteGroup(int id)
{
    QSqlQuery query(DatabaseManager::instance().getDatabase());
    query.prepare(QStringLiteral("DELETE FROM sample_groups WHERE id = :id"));
    query.bindValue(QStringLiteral(":id"), id);
    return execChecked(query);
}

bool SampleGroupRepository::savePhoto(OilPhoto &photo)
{
    QSqlQuery query(DatabaseManager::instance().getDatabase());
    query.prepare(QStringLiteral("INSERT INTO oil_photos (oil_id, image, caption, created_at) "
                                 "VALUES (:o, :img, :cap, :at)"));
    query.bindValue(QStringLiteral(":o"), photo.oilId);
    query.bindValue(QStringLiteral(":img"), photo.image);
    query.bindValue(QStringLiteral(":cap"), photo.caption);
    query.bindValue(QStringLiteral(":at"), QDateTime::currentDateTime().toString(Qt::ISODate));
    if (!execChecked(query))
        return false;
    photo.id = query.lastInsertId().toInt();
    return true;
}

QVector<OilPhoto> SampleGroupRepository::getPhotosByOil(int oilId, bool withImage)
{
    QVector<OilPhoto> photos;
    QSqlQuery query(DatabaseManager::instance().getDatabase());
    query.prepare(QStringLiteral("SELECT id, oil_id, caption, created_at%1 FROM oil_photos WHERE oil_id = :o ORDER BY id")
                      .arg(withImage ? QStringLiteral(", image") : QString()));
    query.bindValue(QStringLiteral(":o"), oilId);
    if (!execChecked(query))
        return photos;
    while (query.next()) {
        OilPhoto photo;
        photo.id = query.value(0).toInt();
        photo.oilId = query.value(1).toInt();
        photo.caption = query.value(2).toString();
        photo.createdAt = QDateTime::fromString(query.value(3).toString(), Qt::ISODate);
        if (withImage)
            photo.image = query.value(4).toByteArray();
        photos.append(photo);
    }
    return photos;
}

bool SampleGroupRepository::deletePhoto(int id)
{
    QSqlQuery query(DatabaseManager::instance().getDatabase());
    query.prepare(QStringLiteral("DELETE FROM oil_photos WHERE id = :id"));
    query.bindValue(QStringLiteral(":id"), id);
    return execChecked(query);
}

bool SampleGroupRepository::execChecked(QSqlQuery &query)
{
    if (!query.exec()) {
        m_lastError = query.lastError().text();
        return false;
    }
    m_lastError.clear();
    return true;
}
