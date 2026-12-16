#include "ClassificationService.h"
#include "ClassificationRepository.h"

#include <QCoreApplication>
#include <QDateTime>

namespace {
// Faixas de grau API convencionais na industria do petroleo (nao e uma
// escolha arbitraria desta implementacao, ao contrario das constantes de
// ComparisonService/StatisticsService - estes limites sao padrao de
// classificacao de oleo cru por densidade).
constexpr double kLightMinApi = 31.1;   // Leve: > 31.1
constexpr double kMediumMinApi = 22.3;  // Medio: 22.3 - 31.1
constexpr double kHeavyMinApi = 10.0;   // Pesado: 10.0 - 22.3
// Extra-Pesado: < 10.0
}

ClassificationService::ClassificationService(ClassificationRepository *repository)
    : m_repository(repository)
{
}

QVector<QString> ClassificationService::getAvailableCategories() const
{
    // DE PROPOSITO fora do tr() (Fase 11, Planejamento.md - auditoria de
    // strings sem tr(), achado correlato ao Padrao 1): estas 4 categorias
    // sao gravadas direto em ClassificationRepository::saveClassification()
    // (dado persistido no banco) e comparadas por igualdade em
    // classifyOil() (.contains(category) logo abaixo) e em
    // suggestCategory() (mesmos literais). Mesma classe de risco que
    // "razao"/"area" (CorrelationDialog) e "FID"/"MS"
    // (GeochemistryTableWidget) - tr() aqui mudaria o que fica salvo e
    // quebraria a comparacao, nao e so texto de tela.
    return {
        QStringLiteral("Leve"),
        QStringLiteral("Médio"),
        QStringLiteral("Pesado"),
        QStringLiteral("Extra-Pesado"),
    };
}

QString ClassificationService::suggestCategory(const Oil &oil) const
{
    if (!oil.apiGravity())
        return QString();

    const double api = *oil.apiGravity();
    if (api >= kLightMinApi)
        return QStringLiteral("Leve");
    if (api >= kMediumMinApi)
        return QStringLiteral("Médio");
    if (api >= kHeavyMinApi)
        return QStringLiteral("Pesado");
    return QStringLiteral("Extra-Pesado");
}

bool ClassificationService::classifyOil(int id, const QString &category, const QString &notes)
{
    if (!getAvailableCategories().contains(category)) {
        m_lastError = QCoreApplication::translate("ClassificationService",
            "\"%1\" não é uma categoria de classificação válida.").arg(category);
        return false;
    }

    if (!m_repository->saveClassification(id, category, notes, QDateTime::currentDateTime())) {
        m_lastError = m_repository->lastError();
        return false;
    }

    m_lastError.clear();
    return true;
}

ClassificationResult ClassificationService::getClassification(int id) const
{
    return m_repository->getClassification(id);
}
