#include "ExportService.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QTextStream>

ExportService::ExportService(ComparisonService *comparisonService, StatisticsService *statisticsService)
    : m_comparisonService(comparisonService)
    , m_statisticsService(statisticsService)
{
}

bool ExportService::exportOilsToCSV(const QVector<std::shared_ptr<Oil>> &oils, const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        m_lastError = file.errorString();
        return false;
    }

    QTextStream out(&file);

    QStringList escapedHeader;
    for (const QString &column : exportColumns())
        escapedHeader << csvEscape(column);
    out << escapedHeader.join(QLatin1Char(',')) << "\n";

    for (const auto &oil : oils) {
        QStringList escapedFields;
        for (const QString &field : oilToCsvFields(*oil))
            escapedFields << csvEscape(field);
        out << escapedFields.join(QLatin1Char(',')) << "\n";
    }

    m_lastError.clear();
    return true;
}

bool ExportService::exportOilsToJSON(const QVector<std::shared_ptr<Oil>> &oils, const QString &path)
{
    QJsonArray array;
    for (const auto &oil : oils)
        array.append(oilToJson(*oil));

    QFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        m_lastError = file.errorString();
        return false;
    }

    file.write(QJsonDocument(array).toJson(QJsonDocument::Indented));
    m_lastError.clear();
    return true;
}

QString ExportService::formatOilAsText(const Oil &oil) const
{
    const QString depthText = oil.depth()
        ? QStringLiteral("%1 m").arg(*oil.depth())
        : QStringLiteral("não informado");
    const QString apiText = oil.apiGravity()
        ? QString::number(*oil.apiGravity(), 'f', 1)
        : QStringLiteral("não informado");
    const QString yearText = oil.discoveryYear() > 0
        ? QString::number(oil.discoveryYear())
        : QStringLiteral("não informado");
    const QString createdAtText = oil.createdAt().isValid()
        ? oil.createdAt().toString(QStringLiteral("dd/MM/yyyy HH:mm"))
        : QStringLiteral("não informado");

    return QStringLiteral(
        "Amostra: %1 (#%2)\n"
        "País: %3\n"
        "Bacia: %4\n"
        "Formação: %5\n"
        "Tipo: %6\n"
        "Status: %7\n"
        "Ano de descoberta: %8\n"
        "Profundidade: %9\n"
        "Grau API: %10\n"
        "Latitude/Longitude: %11, %12\n"
        "Cadastrado em: %13")
        .arg(oil.displayName())
        .arg(oil.id())
        .arg(oil.country().isEmpty() ? QStringLiteral("não informado") : oil.country())
        .arg(oil.basin().isEmpty() ? QStringLiteral("não informado") : oil.basin())
        .arg(oil.formation().isEmpty() ? QStringLiteral("não informado") : oil.formation())
        .arg(oil.type())
        .arg(oil.status())
        .arg(yearText)
        .arg(depthText)
        .arg(apiText)
        .arg(oil.latitude())
        .arg(oil.longitude())
        .arg(createdAtText);
}
