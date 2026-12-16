#ifndef COMPARISONSERVICE_H
#define COMPARISONSERVICE_H

#include "ComparisonResult.h"
#include "Oil.h"

#include <QMap>
#include <QString>
#include <QVector>
#include <memory>

class OilService;

// Compara amostras de oleo entre si. Dicionario de classes: Capitulo 4 da
// monografia; estrutura: uml/classes.puml.
//
// findSimilarOils precisa de algum jeito de enumerar todas as amostras pra
// comparar contra a base - o puml nao desenhava essa dependencia
// (corrigido neste commit: ComparisonService ..> OilService : usa),
// resolvida via injecao de OilService no construtor, mesmo padrao usado
// por OilService/OilRepository.
//
// Os candidatos de findSimilarOils vem do cache do OilService, que ja
// devolve shared_ptr<Oil> (nao Oil* cru) - por isso o retorno aqui tambem
// e QVector<shared_ptr<Oil>>, pela mesma razao (evitar ponteiro pendurado
// apos um refreshCache() do OilService).
class ComparisonService
{
public:
    // oilService nao e dono - mesma relacao "usa" de OilRepository em
    // OilService.
    explicit ComparisonService(OilService *oilService);

    ComparisonResult compareOils(const Oil &o1, const Oil &o2) const;

    // Amostras mais similares a base, ordenadas por similaridade
    // decrescente, capadas em limit (limit <= 0 devolve lista vazia).
    QVector<std::shared_ptr<Oil>> findSimilarOils(const Oil &base, int limit) const;

    double calculateSimilarityScore(const Oil &o1, const Oil &o2, int *criteria = nullptr) const;
    QMap<QString, double> calculatePropertyDifferences(const Oil &o1, const Oil &o2) const;

private:
    QString classify(double similarity) const;

    OilService *m_oilService;
};

#endif // COMPARISONSERVICE_H
