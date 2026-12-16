#ifndef CORRELATIONSERVICE_H
#define CORRELATIONSERVICE_H

#include "CorrelationResult.h"

#include <QMap>
#include <QString>
#include <QVector>
#include <optional>

class GeochemistryService;
class OilService;

// Correlaciona uma amostra base com as demais cadastradas, por desvio
// padrao relativo (RSD) de biomarcadores escolhidos - areas de composto
// ou razoes diagnosticas, usuario escolhe. Dicionario de classes:
// Capitulo 4 da monografia; estrutura: uml/classes.puml.
//
// Sem repositorio proprio - calculo sob demanda, nao persiste nada
// (Planejamento.md, Fase 5). GeochemistryService/OilService nao sao donos
// (mesmo padrao de sempre - ver ComparisonService/ClassificationService).
class CorrelationService
{
public:
    CorrelationService(GeochemistryService *geochemistryService, OilService *oilService);

    // base: "área" (biomarcadores sao nomes de composto - area medida
    // via GeochemistryService::getCompounds) ou "razão" (biomarcadores sao
    // formulas de razao - primeiro procura uma OilRatio ja registrada com
    // essa formula pra amostra via GeochemistryService::getRatios(); so
    // recalcula na hora via GeochemistryService::calculateRatio() se nao
    // achar nenhuma. Sem isso, amostras com razao registrada mas sem os
    // compostos brutos cadastrados - caso comum quando o valor vem de uma
    // fonte externa, ex.: literatura - nunca apareceriam numa busca por
    // razao). Qualquer outro valor de base devolve lista vazia.
    //
    // Biomarcador ausente num candidato (composto nao cadastrado, ou
    // formula que falha por faltar composto) entra em
    // CorrelationResult::excludedBiomarkers daquele candidato e nao conta
    // na media; se todos os biomarcadores faltarem, o candidato inteiro
    // fica de fora do ranking. baseOilId nunca aparece nos candidatos.
    // topN <= 0 devolve lista vazia.
    //
    // Ordenado por averageRSD crescente (menor desvio = mais correlato).
    QVector<CorrelationResult> findCorrelatedOils(int baseOilId, const QVector<QString> &biomarkers,
        const QString &base, int topN) const;

    // Desvio padrao relativo populacional (divide por N, mesma convencao
    // de StatisticsService), em %. Vazio ou media zero devolvem 0.0 (sem
    // base de comparacao valida pra uma razao percentual).
    static double calculateRSD(const QVector<double> &values);

    // Valor bruto de cada biomarcador escolhido pra UMA amostra isolada
    // (nao correlaciona com nenhuma outra) - usado pelo grafico radar do
    // CorrelationDialog (Fase 10) pra plotar a serie da amostra BASE (os
    // candidatos ja tem os proprios valores em
    // CorrelationResult::perBiomarkerValue, calculados durante
    // findCorrelatedOils() mesmo, sem repetir consulta). Biomarcador nao
    // calculavel pra esta amostra (composto ausente, formula invalida)
    // simplesmente nao entra no mapa devolvido - mesmo criterio de
    // excludedBiomarkers do lado dos candidatos. base invalido (nem
    // "área" nem "razão") devolve mapa vazio.
    QMap<QString, double> valuesForOil(int oilId, const QVector<QString> &biomarkers, const QString &base) const;

private:
    // Valor de um biomarcador pra uma amostra, no modo escolhido -
    // nullopt quando nao da pra calcular (composto nao cadastrado ou
    // formula invalida pra essa amostra).
    std::optional<double> valueForCompound(int oilId, const QString &compoundName) const;

    // OilRatio ja registrada com essa formula (getRatios()) tem
    // prioridade; so cai pra calculateRatio() se nao achar nenhuma - ver
    // racional em findCorrelatedOils() acima.
    std::optional<double> valueForRatio(int oilId, const QString &formula) const;

    GeochemistryService *m_geochemistryService;
    OilService *m_oilService;
};

#endif // CORRELATIONSERVICE_H
