#ifndef GEOCHEMISTRYSERVICE_H
#define GEOCHEMISTRYSERVICE_H

#include "CompoundMeasurement.h"
#include "OilRatio.h"

#include <QString>
#include <QVector>

class GeochemistryRepository;
class OilRepository;
class OilService;

// Gerencia o perfil geoquimico das amostras de oleo - compostos
// identificados (FID/MS), razoes diagnosticas calculadas a partir deles, e
// as imagens de referencia dos cromatogramas. Dicionario de classes:
// Capitulo 4 da monografia; estrutura: uml/classes.puml.
//
// Repositorios nao sao donos (mesmo padrao de sempre - ver
// ClassificationService/ComparisonService). setFidImage/setMsImage usam
// OilRepository diretamente: as imagens ja moram em Oil::fidImage/msImage
// (BLOB, desde a Fase 1) - este servico so atualiza esses campos, nao cria
// armazenamento proprio (convencoes do projeto). Como essa escrita passa por fora do
// OilService, cada anexo avisa oilService->reloadOil() em seguida - senao o
// cache ficava com a imagem antiga e editar a amostra pela Biblioteca
// apagava o cromatograma recem-anexado (mesma classe do achado C1).
class GeochemistryService
{
public:
    // oilService: nao e dono, nao pode ser nulo - so usado por
    // setFidImage/setMsImage pra manter o cache em dia (ver acima).
    GeochemistryService(GeochemistryRepository *repository, OilRepository *oilRepository,
        OilService *oilService);

    bool addCompound(int oilId, const QString &compoundName, const QString &category,
        const QString &source, double area);

    // Registra uma medicao completa (todos os campos, incluindo os dados
    // brutos do pico) de uma vez - usado por GeochemistryTableWidget, que
    // ja tem os valores parseados da colagem em bloco. Nao esta no
    // uml/classes.puml (que so documenta addCompound() com os 5 campos
    // "principais") - metodo adicional, sinalizado pra eventual sync do
    // diagrama. measurement nao-const: preenche o id gerado de volta
    // (mesmo padrao de GeochemistryRepository::saveCompound).
    bool addCompoundMeasurement(CompoundMeasurement &measurement);

    // dados: um composto por linha, campos separados por tabulacao -
    // "nomeDoComposto<TAB>area[<TAB>tempoDeRetencao]". Aceita virgula
    // decimal brasileira ("12450,5") na area/tempo de retencao. Retorna
    // quantas linhas foram importadas com sucesso; linhas invalidas (sem
    // area numerica reconhecivel, por exemplo) sao ignoradas em vez de
    // interromper o lote.
    int importCompounds(int oilId, const QString &source, const QString &dados);

    // Corrige a area de um composto ja gravado (correcao manual de um pico
    // da integracao automatica). Area negativa ou nao finita e' recusada.
    bool updateCompoundArea(int compoundId, double area);

    // source vazio devolve compostos de FID e MS juntos.
    QVector<CompoundMeasurement> getCompounds(int oilId, const QString &source = QString());

    // Ver GeochemistryServiceRatio.cpp - calculateRatio/registerRatio/
    // getRatios/getSuggestedRatios ficam la (mesmo motivo de separacao de
    // ExportServicePdf.cpp/OilRepositoryMapping.cpp: tamanho de arquivo).
    double calculateRatio(int oilId, const QString &formula);
    bool registerRatio(int oilId, const QString &name, const QString &formula, bool isManual);

    // Grava o valor recebido diretamente (isManual = true), sem tentar
    // calcular via calculateRatio() - pra razoes que ja vem prontas de
    // uma fonte externa (ex.: valores publicados em artigo), sem os
    // compostos individuais cadastrados pra recalcular. Peca que ficou
    // pendente desde o GeochemistryTableWidget (ver comentario de
    // registerRatio() acima). Valor nao finito (NaN/infinito) e' recusado
    // com lastError() preenchido, sem chegar ao banco (achado C4).
    bool registerManualRatio(int oilId, const QString &name, const QString &formula, double value);

    QVector<OilRatio> getRatios(int oilId);
    bool deleteRatio(int ratioId);
    QVector<QString> getSuggestedRatios() const;

    bool setFidImage(int oilId, const QString &path);
    bool setMsImage(int oilId, const QString &path);

    // Ver racional em OilRepository::lastError() - mesmo caso aqui.
    QString lastError() const { return m_lastError; }

private:
    // Le o arquivo de imagem em path pra QByteArray e grava via
    // OilRepository::updateOil - reusado por setFidImage/setMsImage.
    bool setOilImage(int oilId, const QString &path, bool isFid);

    // Resolve os nomes de composto usados em formula para as areas
    // cadastradas da amostra e avalia a expressao aritmetica resultante -
    // ver GeochemistryServiceRatio.cpp.
    bool evaluateFormula(int oilId, const QString &formula, double &result);

    GeochemistryRepository *m_repository;
    OilRepository *m_oilRepository;
    OilService *m_oilService;
    QString m_lastError;
};

#endif // GEOCHEMISTRYSERVICE_H
