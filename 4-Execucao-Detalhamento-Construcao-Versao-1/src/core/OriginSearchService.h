#ifndef ORIGINSEARCHSERVICE_H
#define ORIGINSEARCHSERVICE_H

#include <QHash>
#include <QString>
#include <QStringList>
#include <QVector>
#include <optional>
#include <utility>

class GeochemistryService;
class OilService;

struct SimilarityMatch
{
    int oilId = -1;
    QString name;
    QString country;
    QString basin;
    QString type;
    bool libraryOil = false;   // oleo do Biomarker Guide
    double r = 0.0;            // Pearson nas razoes padronizadas
    int ratioCount = 0;        // razoes em comum usadas
    bool withinRange = false;  // r >= menor r entre as referencias
};

struct OriginSearchResult
{
    QVector<SimilarityMatch> matches;            // do mais ao menos parecido
    std::optional<std::pair<double, double>> range;  // faixa entre as referencias
    QString suggestion;
    QString error;
};

// Busca de similaridade e origem de uma amostra contra o banco inteiro
// (inclusive os oleos de referencia do Biomarker Guide, depois de
// instalados por ReferenceLibraryService). Mesmo metodo da correlacao com
// Campos do artigo (figuras_biomarcadores.R): cada razao de similaridade
// e' padronizada (z-score) sobre todas as amostras que a tem, e a
// semelhanca entre duas amostras e' o r de Pearson dos z-scores nas
// razoes que as duas tem (minimo de minRatios). Com um grupo de
// referencia, a faixa e' a de TODOS os pares entre as referencias e a
// amostra "fica dentro" se o r chega ao menor deles.
// A origem sugerida e' so indicacao ("compativel com"), nunca atribuicao.
class OriginSearchService
{
public:
    OriginSearchService(OilService *oilService, GeochemistryService *geochemistryService);

    OriginSearchResult search(int oilId, const QVector<int> &referenceOilIds = {}, int minRatios = 8);
    // Varias amostras de uma vez (importacao em lote): monta a padronizacao
    // UMA vez e devolve so as `keep` mais parecidas de cada uma. Amostra sem
    // razoes suficientes fica de fora do resultado.
    // Tipo sugerido pelos vizinhos: entre as 3 mais parecidas com r >= 0,80 e
    // tipo conhecido (nao "Outro"), o tipo que reune 2 ou mais votos e a
    // maioria. Vazio se nao ha consenso. So vale como apoio quando o perfil
    // sozinho nao decide (OilOriginClassifier indeterminado).
    static QString neighborType(const OriginSearchResult &result);
    // Uma linha por amostra com razoes suficientes: "nome (tipo): 3 mais
    // parecidas [tipo] r=... | origem sugerida" - para o relatorio da importacao.
    // `neighborTypes` (opcional) recebe o tipo dos vizinhos por amostra (neighborType).
    QStringList describeBatch(const QVector<int> &oilIds, QHash<int, QString> *neighborTypes = nullptr);
    QHash<int, OriginSearchResult> searchMany(const QVector<int> &oilIds, int minRatios = 8, int keep = 5);
    static QStringList similarityRatios();

private:
    using Values = QHash<QString, double>;
    QHash<int, Values> standardizedRatios() const;
    OriginSearchResult searchIn(const QHash<int, Values> &z, int oilId, const QVector<int> &referenceOilIds,
        int minRatios) const;
    OilService *m_oilService;
    GeochemistryService *m_geochemistryService;
};

#endif // ORIGINSEARCHSERVICE_H
