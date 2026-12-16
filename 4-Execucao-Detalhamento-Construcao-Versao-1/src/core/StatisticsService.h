#ifndef STATISTICSSERVICE_H
#define STATISTICSSERVICE_H

#include "Oil.h"
#include "StatisticsData.h"

#include <QJsonObject>
#include <QMap>
#include <QString>
#include <QVector>
#include <memory>

// Analise estatistica de um conjunto de amostras de oleo. Dicionario de
// classes: Capitulo 4 da monografia; estrutura: uml/classes.puml.
//
// Sem estado/dependencias - todo metodo recebe o conjunto de amostras a
// analisar por parametro (diferente de ComparisonService::findSimilarOils,
// que precisou de OilService injetado porque tinha que enumerar as
// amostras por conta propria; aqui quem chama ja decide o conjunto -
// getAllOils(), getOilsFiltered(), etc).
class StatisticsService
{
public:
    StatisticsService() = default;

    StatisticsData calculateAPIGravityStats(const QVector<std::shared_ptr<Oil>> &oils) const;
    StatisticsData calculateDepthStats(const QVector<std::shared_ptr<Oil>> &oils) const;

    QMap<QString, int> getCountryDistribution(const QVector<std::shared_ptr<Oil>> &oils) const;
    QMap<QString, int> getTypeDistribution(const QVector<std::shared_ptr<Oil>> &oils) const;
    QMap<QString, int> getStatusDistribution(const QVector<std::shared_ptr<Oil>> &oils) const;
    QMap<QString, int> getBasinDistribution(const QVector<std::shared_ptr<Oil>> &oils) const;

    QJsonObject generateStatisticalReport(const QVector<std::shared_ptr<Oil>> &oils) const;

private:
    static StatisticsData computeStats(const QVector<double> &values);
    static QMap<QString, int> distributionBy(const QVector<std::shared_ptr<Oil>> &oils,
        QString (Oil::*getter)() const);
    static QJsonObject toJson(const StatisticsData &stats);
    static QJsonObject toJson(const QMap<QString, int> &distribution);
};

#endif // STATISTICSSERVICE_H
