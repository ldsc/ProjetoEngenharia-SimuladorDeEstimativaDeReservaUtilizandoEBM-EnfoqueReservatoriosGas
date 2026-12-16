#ifndef CLASSIFICATIONSERVICE_H
#define CLASSIFICATIONSERVICE_H

#include "ClassificationResult.h"
#include "Oil.h"

#include <QString>
#include <QVector>

class ClassificationRepository;

// Apoia a classificacao das amostras de oleo - a decisao final e sempre
// do usuario. Dicionario de classes: Capitulo 4 da monografia; estrutura:
// uml/classes.puml.
//
// IMPORTANTE (nao relitigar sem pedir explicitamente - ver convencoes do projeto):
// classificacao e manual. suggestCategory() so sugere, com base no grau
// API da amostra, a titulo de apoio - nao decide nada e nao e machine
// learning. Quem decide e registra a categoria final e o usuario, via
// classifyOil(). Sem treinamento de modelo, sem calculo de confianca
// automatico.
class ClassificationService
{
public:
    // repository nao e dono - mesmo padrao de OilRepository em OilService.
    explicit ClassificationService(ClassificationRepository *repository);

    // Categorias fixas por faixa de grau API (convencao da industria do
    // petroleo - Leve/Medio/Pesado/Extra-Pesado; ver suggestCategory()).
    // Nao ha lista configuravel pelo usuario ainda; se isso mudar, revisar
    // aqui e no dicionario de classes.
    QVector<QString> getAvailableCategories() const;

    // Sugestao a partir do grau API, so a titulo de apoio - nunca decide
    // por conta propria. QString vazia quando a amostra nao tem apiGravity
    // informado (nao ha base pra sugerir nada, optional vazio).
    QString suggestCategory(const Oil &oil) const;

    // Registra a classificacao ESCOLHIDA PELO USUARIO (nao a sugestao).
    // Rejeita categoria fora de getAvailableCategories() - validacao de
    // integridade dos dados, nao uma decisao automatica de classificacao.
    bool classifyOil(int id, const QString &category, const QString &notes);

    // Resultado vazio (ver ClassificationResult) se a amostra ainda nao
    // foi classificada.
    ClassificationResult getClassification(int id) const;

    // Ver racional em OilRepository::lastError() - mesmo caso aqui.
    QString lastError() const { return m_lastError; }

private:
    ClassificationRepository *m_repository;
    QString m_lastError;
};

#endif // CLASSIFICATIONSERVICE_H
