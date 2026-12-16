// Conversao Oil <-> linha SQL (bind na escrita, leitura na volta) para
// OilRepository. Separado de OilRepository.cpp so por tamanho de arquivo
// (convencoes do projeto: ~150 linhas) - mesma classe, mesma responsabilidade de
// persistencia de Oil, so a metade "mapeamento de campos" isolada da
// metade "comandos SQL/CRUD".
#include "OilRepository.h"

#include <QDateTime>
#include <QSqlQuery>
#include <QVariant>

void OilRepository::bindOilFields(QSqlQuery &query, const Oil &oil) const
{
    query.bindValue(":name", oil.name());
    query.bindValue(":country", oil.country());
    query.bindValue(":basin", oil.basin());
    query.bindValue(":formation", oil.formation());
    query.bindValue(":type", oil.type());
    query.bindValue(":status", oil.status());

    // discoveryYear e int puro (nao optional) - grava o valor literal,
    // inclusive 0, nunca NULL (Planejamento.md/uml/classes.puml: so
    // apiGravity/depth sao optional<double>).
    query.bindValue(":discovery_year", oil.discoveryYear());

    // depth/apiGravity sao optional<double> - grava NULL quando vazios,
    // pra nao confundir "nao informado" com 0.0.
    query.bindValue(":depth", oil.depth() ? QVariant(*oil.depth()) : QVariant());
    query.bindValue(":api_gravity", oil.apiGravity() ? QVariant(*oil.apiGravity()) : QVariant());

    query.bindValue(":latitude", oil.latitude());
    query.bindValue(":longitude", oil.longitude());

    // fidImage/msImage sao QByteArray (BLOB), nunca caminho de arquivo.
    query.bindValue(":fid_image", oil.fidImage());
    query.bindValue(":ms_image", oil.msImage());

    query.bindValue(":created_at", oil.createdAt().isValid()
        ? QVariant(oil.createdAt().toString(Qt::ISODate))
        : QVariant());
}

Oil *OilRepository::oilFromQuery(const QSqlQuery &query) const
{
    auto *oil = new Oil();
    oil->setId(query.value("id").toInt());
    oil->setName(query.value("name").toString());
    oil->setCountry(query.value("country").toString());
    oil->setBasin(query.value("basin").toString());
    oil->setFormation(query.value("formation").toString());
    oil->setType(query.value("type").toString());
    oil->setStatus(query.value("status").toString());
    oil->setDiscoveryYear(query.value("discovery_year").toInt());

    const QVariant depth = query.value("depth");
    oil->setDepth(depth.isNull() ? std::nullopt : std::optional<double>(depth.toDouble()));

    const QVariant apiGravity = query.value("api_gravity");
    oil->setApiGravity(apiGravity.isNull() ? std::nullopt : std::optional<double>(apiGravity.toDouble()));

    oil->setLatitude(query.value("latitude").toDouble());
    oil->setLongitude(query.value("longitude").toDouble());
    oil->setFidImage(query.value("fid_image").toByteArray());
    oil->setMsImage(query.value("ms_image").toByteArray());

    const QVariant createdAt = query.value("created_at");
    if (!createdAt.isNull())
        oil->setCreatedAt(QDateTime::fromString(createdAt.toString(), Qt::ISODate));

    return oil;
}
