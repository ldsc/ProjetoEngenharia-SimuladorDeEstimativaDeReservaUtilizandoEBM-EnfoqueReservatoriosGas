#ifndef PROFILEINTEGRATIONSERVICE_H
#define PROFILEINTEGRATIONSERVICE_H

#include "BatchImportWorker.h"
#include "OilOriginClassifier.h"
#include "Chromatogram.h"
#include "ChromatogramRun.h"

#include <QHash>
#include <QMap>
#include <QString>
#include <QStringList>
#include <QVector>
#include <functional>
#include <optional>

class ChromatogramRunRepository;
class GeochemistryRepository;
class OilService;

struct ImportSummary
{
    int samplesCreated = 0;
    int samplesUpdated = 0;
    // Amostras novas que ficariam "Outro" e receberam o tipo sugerido por
    // OilOriginClassifier (tipo -> quantas).
    QMap<QString, int> typesSuggested;
    int runsRegistered = 0;
    int runsIntegrated = 0;
    int ratiosRegistered = 0;
    QStringList warnings;
    QVector<int> createdOilIds;   // amostras novas desta importacao
    // Para cada amostra nova com razoes de biomarcadores: as mais parecidas do
    // banco e a origem compativel (OriginSearchService), uma linha por amostra.
    QStringList similarities;
};

// Integracao automatica dos perfis (Artigo MPB, 02_analises/cromatogramas)
// levada para dentro do programa. Recebe o resultado do
// BatchImportWorker (leitura + integracao, feita em outra thread) e grava
// tudo na thread principal:
//   - cria a amostra (Oil) que ainda nao existe, pelo codigo normalizado
//     (tipo sugerido por SampleNameNormalizer, status "Pendente");
//   - registra cada injecao em chromatogram_runs (operador, data, metodo,
//     arquivo) e marca a escolhida;
//   - substitui os compostos da integracao anterior daquela tecnica/fracao
//     pelos novos, um por linha, com a familia em category (os
//     biomarcadores ficam separados por fragmentograma no Perfil
//     Geoquimico); n.d. entra com area 0, n.i. nao entra;
//   - recalcula as razoes do BiomarkerRatioCatalog (formula = nome da
//     razao, name = finalidade, isManual = false) - razao registrada a mao
//     pelo usuario com a mesma formula nunca e' sobrescrita.
// Tudo numa transacao so; OilService::oilsChanged() e' emitido uma vez no
// fim (e nao a cada amostra criada - com 300 amostras a interface inteira
// se redesenharia 300 vezes).
class ProfileIntegrationService
{
public:
    ProfileIntegrationService(OilService *oilService, GeochemistryRepository *geochemistryRepository,
        ChromatogramRunRepository *runRepository);

    // Quando definido, a importacao compara cada amostra nova com o banco
    // (razoes dos ions 191/217/259 etc.) e registra em summary.similarities.
    // A funcao recebe os ids das amostras novas, devolve uma linha por amostra
    // e preenche o tipo sugerido pelos vizinhos (amostra que continuou "Outro"
    // pelo perfil e pelo nome ganha esse tipo) (OriginSearchService::describeBatch) - injetada para o servico
    // nao depender da busca de origem.
    using SimilarityDescriber = std::function<QStringList(const QVector<int> &, QHash<int, QString> &)>;
    void setSimilarityDescriber(SimilarityDescriber describer) { m_describeSimilar = std::move(describer); }

    bool persist(const ImportReport &report, ImportSummary &summary,
        const std::function<void(int, int)> &progress = {});

    // Recalcula as razoes do catalogo a partir dos compostos gravados.
    // Devolve quantas razoes ficaram registradas.
    int recalculateRatios(int oilId);

    // Perfil de oleo refinado/combustivel pelos dois criterios do artigo
    // (Ant/(Ant+P) > 0,05 e 2-MA/ΣMP > 0,04, Martins 2024 Fig. S16):
    // devolve os valores em texto, ou vazio se nao bate. So sugere - a
    // classificacao continua do usuario (amostra nova ja entra como
    // "Combustivel"; a existente so ganha aviso).
    QString refinedSignature(int oilId);

    // Tipo de material sugerido pelos dados gravados (OilOriginClassifier):
    // combustivel, oleo derramado (intemperizado), oleo cru ou indeterminado.
    OilOriginClassifier::Suggestion suggestOrigin(int oilId);

    QVector<ChromatogramRun> getRuns(int oilId);
    QVector<ChromatogramRun> getAllRuns();
    // Sinal da injecao escolhida da amostra (technique "FID" ou "MS",
    // fraction "F1"/"F2" no MS).
    std::optional<Chromatogram> selectedChromatogram(int oilId, const QString &technique,
        const QString &fraction = QString());
    // Operadores distintos por amostra (de todas as injecoes) e ano da
    // analise mais recente - Biblioteca/Dashboard.
    QHash<int, QStringList> operatorsByOil();
    QHash<int, int> latestYearByOil();
    QStringList availableOperators();

    QString lastError() const { return m_lastError; }

private:
    int findOrCreateOil(const QString &code, bool &created);
    bool storeCompounds(int oilId, const ImportedRun &imported);
    void flagRefined(int oilId, bool created, ImportSummary &summary);
    void suggestTypeForNew(int oilId, bool created, ImportSummary &summary);

    void describeSimilarities(ImportSummary &summary);

    OilService *m_oilService;
    SimilarityDescriber m_describeSimilar;
    GeochemistryRepository *m_geochemistryRepository;
    ChromatogramRunRepository *m_runRepository;
    QString m_lastError;
};

#endif // PROFILEINTEGRATIONSERVICE_H
