#ifndef BIOMARKERRATIOCATALOG_H
#define BIOMARKERRATIOCATALOG_H

#include <QHash>
#include <QString>
#include <QStringList>
#include <QVector>
#include <functional>

// Areas de uma amostra para o calculo das razoes, com a convencao do
// artigo (catalogo_razoes.py, classe Amostra):
//   - composto ausente do mapa       -> "n.i." (razao vazia, inclusive em soma);
//   - area 0                         -> "n.d." (vazia sozinho; 0 numa soma
//                                       da F1; na F2 uma soma com n.d. fica
//                                       vazia - 29/09/2026 - e no FID tambem,
//                                       como em razoes() de quantificar_fid.py);
//   - area > 0                       -> valor.
// Chave: fracao ("F1", "F2" ou "FID") + nome interno do composto.
// setNdAsZero(true) relaxa a regra da F2 (n.d. vale 0 na soma): so para
// a estimativa sinalizada das razoes cru x refinado (ver
// ProfileIntegrationService::recalculateRatios).
class RatioInputs
{
public:
    void set(const QString &fraction, const QString &name, double area);
    bool isEmpty() const { return m_areas.isEmpty(); }
    void setNdAsZero(bool ndAsZero) { m_ndAsZero = ndAsZero; }

    // Uma area (sozinha) ou a soma de varias, conforme a regra acima. NaN =
    // nao calculavel.
    double s(const QStringList &names, const QString &fraction = QStringLiteral("F1")) const;
    // num/den; den 0 ou nao finito -> NaN.
    double r(const QStringList &num, const QStringList &den, const QString &fraction = QStringLiteral("F1")) const;

private:
    QHash<QString, double> m_areas;
    bool m_ndAsZero = false;
};

struct BiomarkerRatio
{
    QString name;        // tambem a "formula" gravada em OilRatio (chave da razao)
    QString purpose;     // finalidade - vira OilRatio::name
    QString definition;
    QString ions;
    QString references;
    std::function<double(const RatioInputs &)> compute;
};

// Catalogo das razoes diagnosticas do artigo (catalogo_razoes.py, 91
// razoes do GC-MS) mais as do GC-FID (razoes() de quantificar_fid.py),
// com definicao, ions e os trabalhos que as usam - mesmas finalidades das
// tabelas de Nascimento et al. (2025) e Martins et al. (2024).
class BiomarkerRatioCatalog
{
public:
    static const QVector<BiomarkerRatio> &ratios();
    static const BiomarkerRatio *find(const QString &name);
    // Finalidade das razoes de tipo de oleo (cru x refinado) e o sufixo
    // que marca, em OilRatio::name, um valor estimado com n.d. = 0 numa
    // soma da F2 (o grafico desenha esse ponto vazado).
    static QString oilTypePurpose();
    static QString estimateSuffix();
    // Nomes das finalidades, na ordem das tabelas do artigo.
    static QStringList purposes();

private:
    static void addSimilarity(QVector<BiomarkerRatio> &list);
    static void addSourceAndMaturity(QVector<BiomarkerRatio> &list);
    static void addTypeAndWeathering(QVector<BiomarkerRatio> &list);
};

#endif // BIOMARKERRATIOCATALOG_H
