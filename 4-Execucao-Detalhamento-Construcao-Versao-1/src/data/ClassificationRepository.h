#ifndef CLASSIFICATIONREPOSITORY_H
#define CLASSIFICATIONREPOSITORY_H

#include "ClassificationResult.h"

#include <QDateTime>
#include <QString>

// Camada de acesso a dados da classificacao atribuida as amostras de
// oleo - converte operacoes sobre ClassificationResult em comandos SQL
// via DatabaseManager. Dicionario de classes: Capitulo 4 da monografia;
// estrutura: uml/classes.puml.
//
// Mesmo padrao de OilRepository/GeochemistryRepository - ClassificationService
// nao fala com DatabaseManager direto.
class ClassificationRepository
{
public:
    ClassificationRepository() = default;

    // Upsert: uma amostra tem no maximo uma classificacao (oil_id
    // UNIQUE no schema) - reclassificar sobrescreve a categoria/notas/
    // data anteriores, sem manter historico. classifiedAt e responsabilidade
    // de quem chama (ClassificationService), nao gerado aqui.
    bool saveClassification(int oilId, const QString &category, const QString &notes,
        const QDateTime &classifiedAt);

    // Resultado vazio (category vazia, classifiedAt invalido) quando a
    // amostra ainda nao foi classificada - nao e erro, so ausencia.
    ClassificationResult getClassification(int oilId);

    // Ver racional em OilRepository::lastError() - mesmo caso aqui.
    QString lastError() const { return m_lastError; }

private:
    QString m_lastError;
};

#endif // CLASSIFICATIONREPOSITORY_H
