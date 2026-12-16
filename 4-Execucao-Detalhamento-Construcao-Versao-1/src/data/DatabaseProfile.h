#ifndef DATABASEPROFILE_H
#define DATABASEPROFILE_H

#include <QDateTime>
#include <QString>

// Representa uma entrada do registro de perfis de banco (Fase 7) -
// DatabaseProfileManager le/grava essas entradas no JSON de registro.
// Dicionario de classes: Capitulo 4 da monografia.
//
// Struct de dados pura (estereotipo <<struct>> no uml/classes.puml) - campos
// publicos, sem getters/setters, mesma convencao de OilFilter.
struct DatabaseProfile
{
    QString id;
    QString name;
    QString path;
    QDateTime createdAt;
    QDateTime lastAccessedAt;
};

#endif // DATABASEPROFILE_H
