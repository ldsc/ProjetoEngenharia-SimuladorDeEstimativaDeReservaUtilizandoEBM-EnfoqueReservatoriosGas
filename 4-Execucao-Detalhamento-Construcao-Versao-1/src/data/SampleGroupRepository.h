#ifndef SAMPLEGROUPREPOSITORY_H
#define SAMPLEGROUPREPOSITORY_H

#include "SampleGroup.h"

#include <QString>
#include <QVector>

class QSqlQuery;

// Persistencia de SampleGroup (sample_groups + sample_group_members) e de
// OilPhoto (oil_photos), schema v5. Mesmo padrao dos outros repositorios.
class SampleGroupRepository
{
public:
    // Grava o grupo (INSERT se id < 0, senao UPDATE) e substitui a lista de
    // membros pela de group.oilIds. Preenche group.id.
    bool saveGroup(SampleGroup &group);
    QVector<SampleGroup> getAllGroups();
    bool deleteGroup(int id);

    bool savePhoto(OilPhoto &photo);
    // withImage = false so conta/lista (sem ler os BLOBs).
    QVector<OilPhoto> getPhotosByOil(int oilId, bool withImage = true);
    bool deletePhoto(int id);

    QString lastError() const { return m_lastError; }

private:
    bool execChecked(QSqlQuery &query);

    QString m_lastError;
};

#endif // SAMPLEGROUPREPOSITORY_H
