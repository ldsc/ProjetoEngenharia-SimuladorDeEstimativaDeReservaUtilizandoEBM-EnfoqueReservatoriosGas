#ifndef GEOCHEMISTRYREPOSITORY_H
#define GEOCHEMISTRYREPOSITORY_H

#include "CompoundMeasurement.h"
#include "OilRatio.h"

#include <QString>
#include <QStringList>
#include <QVector>

class QSqlQuery;

// Camada de acesso a dados do perfil geoquimico (compostos medidos e
// razoes diagnosticas) - converte operacoes sobre CompoundMeasurement/
// OilRatio em comandos SQL via DatabaseManager. Dicionario de classes:
// Capitulo 4 da monografia; estrutura: uml/classes.puml.
//
// Mesmo padrao de OilRepository/ClassificationRepository -
// GeochemistryService nao fala com DatabaseManager direto.
class GeochemistryRepository
{
public:
    GeochemistryRepository() = default;

    // measurement/ratio nao-const: preenchem o id gerado pelo INSERT de
    // volta no objeto do chamador (mesmo padrao de OilRepository::saveOil).
    bool saveCompound(CompoundMeasurement &measurement);
    QVector<CompoundMeasurement> getCompoundsByOil(int oilId);
    bool deleteCompound(int id);
    // Corrige a area de um composto ja gravado (ex.: pico que a integracao
    // automatica deixou n.d. e o usuario integrou a mao no ChemStation).
    bool updateCompoundArea(int id, double area);
    // Apaga os compostos da amostra vindos de uma integracao anterior -
    // mesma origem (source) e familia (category) em categories. Usado por
    // ProfileIntegrationService antes de gravar uma reintegracao.
    bool deleteCompoundsByCategory(int oilId, const QString &source, const QStringList &categories);

    bool saveRatio(OilRatio &ratio);
    QVector<OilRatio> getRatiosByOil(int oilId);
    bool deleteRatio(int id);

    // Ver racional em OilRepository::lastError() - mesmo caso aqui.
    QString lastError() const { return m_lastError; }

private:
    bool execChecked(QSqlQuery &query);

    QString m_lastError;
};

#endif // GEOCHEMISTRYREPOSITORY_H
