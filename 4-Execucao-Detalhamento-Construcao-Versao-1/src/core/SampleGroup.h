#ifndef SAMPLEGROUP_H
#define SAMPLEGROUP_H

#include <QByteArray>
#include <QDateTime>
#include <QString>
#include <QVector>

// Grupo de amostras definido pelo usuario (ex.: "Grupo A", "Referencias
// Campos") - a unidade de selecao e de cor de todos os graficos (aba
// Graficos/Cromatogramas, Analise Multivariada). isReference: desenhado em
// preto tracejado, como os oleos de referencia nas figuras do artigo.
// color: nome de cor Qt ("#2CA02C").
//
// Struct de dados pura (estereotipo <<struct>>) - sem metodos.
struct SampleGroup
{
    int id = -1;
    QString name;
    QString color;
    bool isReference = false;
    int position = 0;
    QVector<int> oilIds;
};

// Foto de campo/amostra, guardada como BLOB (banco portatil).
struct OilPhoto
{
    int id = -1;
    int oilId = -1;
    QByteArray image;
    QString caption;
    QDateTime createdAt;
};

#endif // SAMPLEGROUP_H
