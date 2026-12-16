// Avaliacao de formulas de razao (evaluateFormula/calculateRatio) de
// GeochemistryService. Separado de GeochemistryService.cpp so por
// tamanho de arquivo (convencoes do projeto: ~150 linhas) - mesma classe, so a
// metade "interpretar formula em texto" isolada do resto (mesmo padrao
// de ExportServicePdf.cpp/OilRepositoryMapping.cpp). A aritmetica em si
// (+, -, *, /, parenteses) fica em ExpressionEvaluator (src/utils/) -
// aqui so a parte especifica de geoquimica: resolver nomes de composto
// pra numero antes de avaliar.
#include "GeochemistryService.h"
#include "GeochemistryRepository.h"
#include "ExpressionEvaluator.h"

#include <QCoreApplication>
#include <QVector>
#include <algorithm>

namespace {
// Substitui todas as ocorrencias de token em text por value, so quando
// cercadas por operador/parenteses/espaco/borda da string - evita trocar
// um nome curto (ex.: "Ts") dentro de um nome maior que o contem.
//
// Limitacao conhecida: nomes de composto que contenham caracteres de
// operador/parenteses (ex.: um composto chamado literalmente "H31(R)")
// nao sao substituidos corretamente - a formula deve usar nomes que nao
// colidam com a sintaxe aritmetica. Aceitavel para um parser simples;
// getSuggestedRatios() (GeochemistryServiceRatio.cpp) eh so uma lista de
// sugestao de texto, nao precisa bater 1:1 com nomes de composto reais.
void replaceWholeToken(QString &text, const QString &token, const QString &value)
{
    if (token.isEmpty())
        return;

    static const QString kBoundaryChars = QStringLiteral("+-*/() \t");
    auto isBoundary = [](QChar c) { return kBoundaryChars.contains(c); };

    int index = 0;
    while ((index = text.indexOf(token, index)) != -1) {
        const int afterIndex = index + token.size();
        const bool leftOk = (index == 0) || isBoundary(text.at(index - 1));
        const bool rightOk = (afterIndex == text.size()) || isBoundary(text.at(afterIndex));
        if (leftOk && rightOk) {
            text.replace(index, token.size(), value);
            index += value.size();
        } else {
            index += 1;
        }
    }
}

// Sobrou alguma letra/simbolo na expressao apos a substituicao? nome de
// composto nao cadastrado - ainda impede o calculo mesmo que so um trecho.
bool hasUnresolvedToken(const QString &text)
{
    static const QString kAllowedChars = QStringLiteral("0123456789.+-*/() \t");
    for (const QChar &c : text) {
        if (!kAllowedChars.contains(c))
            return true;
    }
    return false;
}
}

bool GeochemistryService::evaluateFormula(int oilId, const QString &formula, double &result)
{
    if (formula.trimmed().isEmpty()) {
        m_lastError = QCoreApplication::translate("GeochemistryService", "Fórmula vazia.");
        return false;
    }

    const QVector<CompoundMeasurement> compounds = m_repository->getCompoundsByOil(oilId);
    if (compounds.isEmpty()) {
        m_lastError = QCoreApplication::translate("GeochemistryService",
            "Amostra #%1 não tem compostos cadastrados.").arg(oilId);
        return false;
    }

    // Nomes mais longos primeiro - evita que um nome curto seja
    // substituido dentro de um nome maior que o contem. Composto repetido
    // (mesmo nome em FID e MS, por exemplo): a ultima ocorrencia lida
    // vence - escolha simples documentada aqui, sem UI pra desambiguar
    // ainda.
    QVector<QPair<QString, double>> areas;
    for (const auto &compound : compounds)
        areas.append({compound.compoundName, compound.area});
    std::sort(areas.begin(), areas.end(), [](const auto &a, const auto &b) {
        return a.first.size() > b.first.size();
    });

    QString expression = formula;
    for (const auto &entry : areas)
        replaceWholeToken(expression, entry.first, QString::number(entry.second, 'f', 6));

    if (hasUnresolvedToken(expression)) {
        m_lastError = QCoreApplication::translate("GeochemistryService",
            "Fórmula \"%1\" referencia composto(s) não cadastrado(s) para a amostra #%2.")
            .arg(formula).arg(oilId);
        return false;
    }

    bool ok = false;
    const double value = ExpressionEvaluator::evaluate(expression, ok);
    if (!ok) {
        m_lastError = QCoreApplication::translate("GeochemistryService",
            "Não foi possível interpretar a fórmula \"%1\" (ou ela resulta em divisão por zero).")
            .arg(formula);
        return false;
    }

    result = value;
    m_lastError.clear();
    return true;
}

double GeochemistryService::calculateRatio(int oilId, const QString &formula)
{
    double result = 0.0;
    if (!evaluateFormula(oilId, formula, result))
        return 0.0;
    return result;
}
