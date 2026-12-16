// Persistencia de OilRatio para GeochemistryRepository. Separado de
// GeochemistryRepository.cpp so por tamanho de arquivo (convencoes do projeto: ~150
// linhas) - mesma classe, mesma responsabilidade de persistencia do
// perfil geoquimico, so a metade "razoes" isolada da metade "compostos"
// (mesmo padrao de OilRepository/OilRepositoryMapping).
#include "GeochemistryRepository.h"
#include "DatabaseManager.h"

#include <QCoreApplication>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

// Upsert: uma razao por par (amostra, formula) - indice UNIQUE
// idx_oil_ratios_oil_formula, schema v2 (achado C3 da auditoria).
// Recalcular uma razao ATUALIZA a linha existente; antes era INSERT puro e
// empilhava uma linha nova, e como todo consumidor le ORDER BY id e fica
// com a primeira ocorrencia, o valor antigo e' que continuava valendo em
// PCA/dendrograma/RSD. Mesmo padrao de ClassificationRepository::
// saveClassification().
bool GeochemistryRepository::saveRatio(OilRatio &ratio)
{
    QSqlQuery query(DatabaseManager::instance().getDatabase());
    query.prepare(QStringLiteral(
        "INSERT INTO oil_ratios (oil_id, name, formula, value, is_manual) "
        "VALUES (:oil_id, :name, :formula, :value, :is_manual) "
        "ON CONFLICT(oil_id, formula) DO UPDATE SET "
        "    name = excluded.name, "
        "    value = excluded.value, "
        "    is_manual = excluded.is_manual"));
    query.bindValue(QStringLiteral(":oil_id"), ratio.oilId);
    query.bindValue(QStringLiteral(":name"), ratio.name);
    query.bindValue(QStringLiteral(":formula"), ratio.formula);
    query.bindValue(QStringLiteral(":value"), ratio.value);
    query.bindValue(QStringLiteral(":is_manual"), ratio.isManual ? 1 : 0);

    if (!execChecked(query))
        return false;

    // lastInsertId() so vale pro ramo INSERT - um UPDATE nao mexe no
    // last_insert_rowid() do SQLite e devolveria um id de outra linha.
    // Busca pela chave, que serve pros dois ramos.
    QSqlQuery idQuery(DatabaseManager::instance().getDatabase());
    idQuery.prepare(QStringLiteral(
        "SELECT id FROM oil_ratios WHERE oil_id = :oil_id AND formula = :formula"));
    idQuery.bindValue(QStringLiteral(":oil_id"), ratio.oilId);
    idQuery.bindValue(QStringLiteral(":formula"), ratio.formula);

    if (!execChecked(idQuery) || !idQuery.next())
        return false;

    ratio.id = idQuery.value(0).toInt();
    return true;
}

QVector<OilRatio> GeochemistryRepository::getRatiosByOil(int oilId)
{
    QSqlQuery query(DatabaseManager::instance().getDatabase());
    query.prepare(QStringLiteral(
        "SELECT id, oil_id, name, formula, value, is_manual FROM oil_ratios "
        "WHERE oil_id = :oil_id ORDER BY id"));
    query.bindValue(QStringLiteral(":oil_id"), oilId);

    QVector<OilRatio> result;
    if (!execChecked(query))
        return result;

    while (query.next()) {
        OilRatio ratio;
        ratio.id = query.value(0).toInt();
        ratio.oilId = query.value(1).toInt();
        ratio.name = query.value(2).toString();
        ratio.formula = query.value(3).toString();
        ratio.value = query.value(4).toDouble();
        ratio.isManual = query.value(5).toInt() != 0;
        result.append(ratio);
    }
    return result;
}

bool GeochemistryRepository::deleteRatio(int id)
{
    QSqlQuery query(DatabaseManager::instance().getDatabase());
    query.prepare(QStringLiteral("DELETE FROM oil_ratios WHERE id = :id"));
    query.bindValue(QStringLiteral(":id"), id);

    if (!execChecked(query))
        return false;
    if (query.numRowsAffected() == 0) {
        m_lastError = QCoreApplication::translate("GeochemistryRepository",
            "Razão #%1 não encontrada para remoção.").arg(id);
        return false;
    }
    return true;
}
