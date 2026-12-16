// Mapeamento Oil -> campos CSV/JSON para ExportService. Separado de
// ExportService.cpp so por tamanho de arquivo (convencoes do projeto: ~150 linhas) -
// mesma classe, mesma responsabilidade de exportacao, so a metade
// "mapeamento de campos" isolada da metade "escrita do arquivo".
#include "ExportService.h"

#include <QJsonValue>

QStringList ExportService::exportColumns()
{
    // Todos os campos de Oil exceto fidImage/msImage (BLOB binario, nao
    // faz sentido em texto/JSON). Nomes em ingles/camelCase, mesma
    // convencao dos outros JSONs do projeto (StatisticsService::
    // generateStatisticalReport) - rotulos em portugues ficam so em
    // formatOilAsText(), que e pra leitura humana.
    //
    // CSV usa virgula como separador e ponto como decimal (RFC 4180/
    // padrao internacional) - decisao desta implementacao, nao "virgula
    // decimal brasileira" (essa convencao do convencoes do projeto e so pra parsing
    // de entrada do usuario em GeochemistryService, nao pra formato de
    // arquivo exportado aqui). Ajustar se o laboratorio precisar de outro
    // formato pro Excel.
    return {
        QStringLiteral("id"), QStringLiteral("name"), QStringLiteral("country"),
        QStringLiteral("basin"), QStringLiteral("formation"), QStringLiteral("type"),
        QStringLiteral("status"), QStringLiteral("discoveryYear"), QStringLiteral("depth"),
        QStringLiteral("apiGravity"), QStringLiteral("latitude"), QStringLiteral("longitude"),
        QStringLiteral("createdAt"),
    };
}

QString ExportService::csvEscape(const QString &field)
{
    if (!field.contains(',') && !field.contains('"') && !field.contains('\n'))
        return field;

    QString escaped = field;
    escaped.replace(QLatin1Char('"'), QStringLiteral("\"\""));
    return QLatin1Char('"') + escaped + QLatin1Char('"');
}

QStringList ExportService::oilToCsvFields(const Oil &oil)
{
    return {
        QString::number(oil.id()),
        oil.name(),
        oil.country(),
        oil.basin(),
        oil.formation(),
        oil.type(),
        oil.status(),
        QString::number(oil.discoveryYear()),
        oil.depth() ? QString::number(*oil.depth()) : QString(),
        oil.apiGravity() ? QString::number(*oil.apiGravity()) : QString(),
        QString::number(oil.latitude()),
        QString::number(oil.longitude()),
        oil.createdAt().isValid() ? oil.createdAt().toString(Qt::ISODate) : QString(),
    };
}

QJsonObject ExportService::oilToJson(const Oil &oil)
{
    QJsonObject json;
    json.insert(QStringLiteral("id"), oil.id());
    json.insert(QStringLiteral("name"), oil.name());
    json.insert(QStringLiteral("country"), oil.country());
    json.insert(QStringLiteral("basin"), oil.basin());
    json.insert(QStringLiteral("formation"), oil.formation());
    json.insert(QStringLiteral("type"), oil.type());
    json.insert(QStringLiteral("status"), oil.status());
    json.insert(QStringLiteral("discoveryYear"), oil.discoveryYear());

    // depth/apiGravity: JSON null quando optional vazio - nao confundir
    // "nao informado" com 0.0 (mesma convencao usada em toda a persistencia).
    json.insert(QStringLiteral("depth"), oil.depth() ? QJsonValue(*oil.depth()) : QJsonValue());
    json.insert(QStringLiteral("apiGravity"), oil.apiGravity() ? QJsonValue(*oil.apiGravity()) : QJsonValue());

    json.insert(QStringLiteral("latitude"), oil.latitude());
    json.insert(QStringLiteral("longitude"), oil.longitude());
    json.insert(QStringLiteral("createdAt"),
        oil.createdAt().isValid() ? QJsonValue(oil.createdAt().toString(Qt::ISODate)) : QJsonValue());
    return json;
}
