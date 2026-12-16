#include "StatisticsService.h"

#include <algorithm>
#include <cmath>

StatisticsData StatisticsService::computeStats(const QVector<double> &values)
{
    StatisticsData stats;
    stats.count = values.size();
    if (values.isEmpty())
        return stats;

    double sum = 0.0;
    stats.min = values.first();
    stats.max = values.first();
    for (double v : values) {
        sum += v;
        stats.min = std::min(stats.min, v);
        stats.max = std::max(stats.max, v);
    }
    stats.mean = sum / values.size();

    double squaredDiffSum = 0.0;
    for (double v : values) {
        const double diff = v - stats.mean;
        squaredDiffSum += diff * diff;
    }
    // Desvio padrao populacional (divide por N, nao N-1): as amostras com
    // valor informado sao tratadas como "a populacao" analisada aqui, nao
    // como amostra estatistica de um universo maior. Escolha desta
    // implementacao - nao ha formula definida em convencoes do projeto/Planejamento.md/
    // monografia, so "media, desvio padrao, minimo e maximo".
    stats.stdDev = std::sqrt(squaredDiffSum / values.size());

    return stats;
}

StatisticsData StatisticsService::calculateAPIGravityStats(const QVector<std::shared_ptr<Oil>> &oils) const
{
    QVector<double> values;
    for (const auto &oil : oils) {
        if (oil->apiGravity())
            values.append(*oil->apiGravity());
    }
    return computeStats(values);
}

StatisticsData StatisticsService::calculateDepthStats(const QVector<std::shared_ptr<Oil>> &oils) const
{
    QVector<double> values;
    for (const auto &oil : oils) {
        if (oil->depth())
            values.append(*oil->depth());
    }
    return computeStats(values);
}

QMap<QString, int> StatisticsService::distributionBy(const QVector<std::shared_ptr<Oil>> &oils,
    QString (Oil::*getter)() const)
{
    QMap<QString, int> distribution;
    for (const auto &oil : oils)
        ++distribution[(oil.get()->*getter)()];
    return distribution;
}

QMap<QString, int> StatisticsService::getCountryDistribution(const QVector<std::shared_ptr<Oil>> &oils) const
{
    return distributionBy(oils, &Oil::country);
}

QMap<QString, int> StatisticsService::getTypeDistribution(const QVector<std::shared_ptr<Oil>> &oils) const
{
    return distributionBy(oils, &Oil::type);
}

QMap<QString, int> StatisticsService::getStatusDistribution(const QVector<std::shared_ptr<Oil>> &oils) const
{
    return distributionBy(oils, &Oil::status);
}

QMap<QString, int> StatisticsService::getBasinDistribution(const QVector<std::shared_ptr<Oil>> &oils) const
{
    return distributionBy(oils, &Oil::basin);
}

QJsonObject StatisticsService::toJson(const StatisticsData &stats)
{
    QJsonObject json;
    json.insert(QStringLiteral("mean"), stats.mean);
    json.insert(QStringLiteral("stdDev"), stats.stdDev);
    json.insert(QStringLiteral("min"), stats.min);
    json.insert(QStringLiteral("max"), stats.max);
    json.insert(QStringLiteral("count"), stats.count);
    return json;
}

QJsonObject StatisticsService::toJson(const QMap<QString, int> &distribution)
{
    QJsonObject json;
    for (auto it = distribution.constBegin(); it != distribution.constEnd(); ++it)
        json.insert(it.key(), it.value());
    return json;
}

QJsonObject StatisticsService::generateStatisticalReport(const QVector<std::shared_ptr<Oil>> &oils) const
{
    QJsonObject report;
    report.insert(QStringLiteral("totalCount"), oils.size());
    report.insert(QStringLiteral("apiGravity"), toJson(calculateAPIGravityStats(oils)));
    report.insert(QStringLiteral("depth"), toJson(calculateDepthStats(oils)));
    report.insert(QStringLiteral("countryDistribution"), toJson(getCountryDistribution(oils)));
    report.insert(QStringLiteral("typeDistribution"), toJson(getTypeDistribution(oils)));
    report.insert(QStringLiteral("statusDistribution"), toJson(getStatusDistribution(oils)));
    return report;
}
