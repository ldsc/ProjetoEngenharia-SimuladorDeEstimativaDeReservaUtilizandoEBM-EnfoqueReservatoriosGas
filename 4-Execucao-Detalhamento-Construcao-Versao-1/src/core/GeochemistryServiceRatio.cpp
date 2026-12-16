// registerRatio/getRatios/getSuggestedRatios de GeochemistryService.
// Separado de GeochemistryService.cpp/GeochemistryServiceFormula.cpp so
// por tamanho de arquivo (convencoes do projeto: ~150 linhas) - mesma classe, so a
// metade "registro/consulta de razoes" isolada do resto (mesmo padrao de
// ExportServicePdf.cpp/OilRepositoryMapping.cpp).
#include "GeochemistryService.h"
#include "GeochemistryRepository.h"

#include <QCoreApplication>

#include <cmath>

namespace {
// Razoes classicas da literatura (fonte:
// src/core/dados/razoes_classicas.txt, ~55 razoes organizadas por
// categoria de biomarcador/fragmentograma) - lista fixa, so como
// sugestao/preenchimento rapido no campo formula da futura tela; o campo
// continua livremente editavel pelo usuario (nao valida contra esta
// lista).
const QStringList kSuggestedRatios = {
    // Terpanos (m/z 191)
    QStringLiteral("Tr22/Tr21"),
    QStringLiteral("Tr24/Tr23"),
    QStringLiteral("Tet24/Tr26"),
    QStringLiteral("Tr26/Tr25"),
    QStringLiteral("Tr29/Tr28"),
    QStringLiteral("Ts/(Ts + Tm)"),
    QStringLiteral("NH28/H30"),
    QStringLiteral("NH29/H30"),
    QStringLiteral("H31(R)/H30"),
    QStringLiteral("H31 S/(S + R)"),
    QStringLiteral("H32 S/(S + R)"),
    QStringLiteral("H35 S/H34 S"),
    QStringLiteral("M30/H30"),
    QStringLiteral("H29/H30"),
    QStringLiteral("Tr23/H30"),
    QStringLiteral("Gam/H30"),
    // Esteranos - diasteranos vs regulares (TPPs, m/z 259)
    QStringLiteral("TPP/Dia"),
    QStringLiteral("TPP/(TPP+Dia)"),
    // Esteranos regulares (sem cabecalho m/z no arquivo original, m/z 217 por convencao)
    QStringLiteral("C27/C29"),
    QStringLiteral("C28/C27"),
    QStringLiteral("C28/C29"),
    QStringLiteral("C29 20S / (20S + 20R)"),
    QStringLiteral("C29αα 20S/ (20S + R)"),
    QStringLiteral("C29ββ/ (C29ββ + αα)"),
    QStringLiteral("C28 20S/ (20S + 20R)"),
    QStringLiteral("C28αα 20S/ (20S + R)"),
    QStringLiteral("C28ββ/ (C28ββ + αα)"),
    QStringLiteral("C27 20S / (20S + 20R)"),
    QStringLiteral("C27αα 20S/ (20S + R)"),
    QStringLiteral("C27ββ/ (C27ββ + αα)"),
    QStringLiteral("Dia27R/Dia 27S"),
    QStringLiteral("Dia27/C27"),
    QStringLiteral("Homopreg/Preg"),
    QStringLiteral("Hop/Ste"),
    // Aromaticos - fenantrenos/metilfenantrenos (m/z 178, m/z 192)
    QStringLiteral("Ant/(Ant + Ph)"),
    QStringLiteral("2MA/ΣMP"),
    // TAS - esteranos triaromaticos (m/z 257)
    QStringLiteral("SC26/(RC26+SC27)"),
    QStringLiteral("SC28/(RC26+SC27)"),
    QStringLiteral("RC27/(RC26+SC27)"),
    QStringLiteral("RC28/(RC26+SC27)"),
    QStringLiteral("C20 TAS/C28 TAS 20R"),
    QStringLiteral("C28 TAS 20S/C28 TAS 20R"),
    QStringLiteral("C27 TAS 20R/C28 TAS 20R"),
    QStringLiteral("C20 TAS/C30H"),
    QStringLiteral("C28 TAS 20S/C30H"),
    QStringLiteral("C20 TAS/C21 TAS"),
    QStringLiteral("C20TAS/(C26R+C27S TAS)"),
    // Dibenzotiofenos (m/z 198)
    QStringLiteral("DR-4-MDBT/1-MDBT"),
    // Terpanos - fracao F2 / hopanos estendidos (m/z 191 de F2)
    QStringLiteral("C32/C33"),
    QStringLiteral("C34/C32"),
    QStringLiteral("C35/C32"),
    QStringLiteral("C32/ΣBH"),
    QStringLiteral("C33/ΣBH"),
    QStringLiteral("C34/ΣBH"),
    QStringLiteral("C35/ΣBH"),
};
}

// isManual e gravado como metadado da razao (indica que o registro foi
// escolhido/confirmado manualmente pelo usuario, ao inves de gerado em
// lote), mas o valor em si vem sempre de calculateRatio() - o
// uml/classes.puml nao declara um parametro "valor" separado pra
// registerRatio(); sobrescrita manual do numero fica pra quando a tela
// (GeochemistryTableWidget) existir, com um metodo dedicado.
bool GeochemistryService::registerRatio(int oilId, const QString &name, const QString &formula, bool isManual)
{
    double value = 0.0;
    if (!evaluateFormula(oilId, formula, value))
        return false;

    OilRatio ratio;
    ratio.oilId = oilId;
    ratio.name = name;
    ratio.formula = formula;
    ratio.value = value;
    ratio.isManual = isManual;

    if (!m_repository->saveRatio(ratio)) {
        m_lastError = m_repository->lastError();
        return false;
    }

    m_lastError.clear();
    return true;
}

bool GeochemistryService::registerManualRatio(int oilId, const QString &name, const QString &formula, double value)
{
    // Achado C4 da auditoria: unico caminho que gravava razao sem filtro -
    // NaN/infinito chegava ao PCA/dendrograma (NaN em toda comparacao da
    // busca do par mais proximo). Mesmo criterio de ExpressionEvaluator
    // no caminho calculado (std::isfinite()).
    if (!std::isfinite(value)) {
        m_lastError = QCoreApplication::translate("GeochemistryService",
            "Valor da razão \"%1\" não é um número finito (NaN ou infinito) - não foi gravado.")
            .arg(formula);
        return false;
    }

    OilRatio ratio;
    ratio.oilId = oilId;
    ratio.name = name;
    ratio.formula = formula;
    ratio.value = value;
    ratio.isManual = true;

    if (!m_repository->saveRatio(ratio)) {
        m_lastError = m_repository->lastError();
        return false;
    }

    m_lastError.clear();
    return true;
}

QVector<OilRatio> GeochemistryService::getRatios(int oilId)
{
    return m_repository->getRatiosByOil(oilId);
}

QVector<QString> GeochemistryService::getSuggestedRatios() const
{
    return kSuggestedRatios;
}

bool GeochemistryService::deleteRatio(int ratioId)
{
    if (!m_repository->deleteRatio(ratioId)) {
        m_lastError = m_repository->lastError();
        return false;
    }
    m_lastError.clear();
    return true;
}
