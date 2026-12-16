#ifndef SAMPLEGROUPSERVICE_H
#define SAMPLEGROUPSERVICE_H

#include "SampleGroup.h"

#include <QColor>
#include <QString>
#include <QVector>

#include <optional>

class SampleGroupRepository;

// Grupos de amostras e fotos (schema v5) - a interface (aba Graficos,
// Cromatogramas, Biblioteca) passa sempre por aqui, nunca pelo
// repositorio (convencoes do projeto). Paleta padrao dos grupos novos: as cores do
// artigo (A verde, B azul, C vermelho; referencia preta).
class SampleGroupService
{
public:
    explicit SampleGroupService(SampleGroupRepository *repository);

    QVector<SampleGroup> getGroups();
    bool saveGroup(SampleGroup &group);
    bool deleteGroup(int id);
    // Cor sugerida para o n-esimo grupo criado.
    static QColor defaultColor(int index);
    // Grupo de cada amostra (o primeiro, se estiver em mais de um).
    QHash<int, SampleGroup> groupByOil();

    bool addPhoto(int oilId, const QString &path, const QString &caption);
    // Imagem ja pronta (perfis embutidos da biblioteca): grava os bytes como estao.
    bool addPhotoData(int oilId, const QByteArray &image, const QString &caption);
    QVector<OilPhoto> getPhotos(int oilId, bool withImage = true);
    bool deletePhoto(int id);
    // Foto de perfil cromatografico: a legenda comeca com a marca do sinal
    // ("[FID]", "[F1 m/z 191]"), e a grade de fotos da aba Cromatogramas
    // mostra a foto do sinal escolhido. Sem foto marcada na amostra, vale a
    // primeira foto (foto de campo, como antes); com fotos marcadas mas
    // nenhuma do sinal, nenhuma - nao mostra o m/z 191 no lugar do m/z 217.
    static QString traceTag(const QString &technique, const QString &fraction, int channel);
    static bool isTracePhoto(const QString &caption);
    static std::optional<OilPhoto> photoForTrace(const QVector<OilPhoto> &photos, const QString &tag);

    QString lastError() const { return m_lastError; }

private:
    SampleGroupRepository *m_repository;
    QString m_lastError;
};

#endif // SAMPLEGROUPSERVICE_H
