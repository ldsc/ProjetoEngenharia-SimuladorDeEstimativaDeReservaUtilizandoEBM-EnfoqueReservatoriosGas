#include "Oil.h"

bool Oil::isValid() const
{
    return !m_name.trimmed().isEmpty()
        && isValidType(m_type)
        && isValidStatus(m_status);
}

const QStringList &Oil::validTypes()
{
    // v5 (importacao em lote de cromatogramas, out/2026): as pastas do
    // laboratorio tem rocha geradora (extrato), combustivel/derivado e
    // outros alem de oleo cru ("Óleo cru") e oleo derramado. Os dois
    // valores antigos continuam valendo - nenhum dado existente muda.
    // v6 (dez/2026): "Natural" passou a "Óleo cru" (migracao 5->6 renomeia) e
    // entrou "Desemulsificante" (ensaios de dosagem em ppm de produtos DM-...).
    static const QStringList kTypes = {QStringLiteral("Óleo cru"), QStringLiteral("Derramado"),
        QStringLiteral("Combustível"), QStringLiteral("Rocha geradora"), QStringLiteral("Desemulsificante"),
        QStringLiteral("Outro")};
    return kTypes;
}

const QStringList &Oil::validStatuses()
{
    static const QStringList kStatuses = {
        QStringLiteral("Fresco"), QStringLiteral("Biodegradado"), pendingStatus()};
    return kStatuses;
}

const QString &Oil::pendingStatus()
{
    static const QString kPending = QStringLiteral("Pendente");
    return kPending;
}

bool Oil::isValidType(const QString &type)
{
    return validTypes().contains(type, Qt::CaseSensitive);
}

bool Oil::isValidStatus(const QString &status)
{
    return validStatuses().contains(status, Qt::CaseSensitive);
}

QString Oil::displayName() const
{
    if (!m_name.trimmed().isEmpty())
        return m_name;
    return QStringLiteral("Oleo #%1").arg(m_id);
}
