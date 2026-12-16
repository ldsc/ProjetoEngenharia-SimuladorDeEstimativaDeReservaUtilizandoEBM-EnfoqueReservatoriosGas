#ifndef CHROMATOGRAMRUNREPOSITORY_H
#define CHROMATOGRAMRUNREPOSITORY_H

#include "ChromatogramRun.h"

#include <QHash>
#include <QString>
#include <QVector>

class QSqlQuery;

// Persistencia de ChromatogramRun (tabela chromatogram_runs, schema v5).
// Mesmo padrao de GeochemistryRepository - os servicos nao falam com
// DatabaseManager direto.
class ChromatogramRunRepository
{
public:
    // Upsert pela chave (technique, file_name, acquired_at): reimportar a
    // mesma pasta atualiza a linha. Preenche run.id.
    bool saveRun(ChromatogramRun &run);
    // withTrace = false nao le o BLOB (lista/tabela de injecoes).
    QVector<ChromatogramRun> getRunsByOil(int oilId, bool withTrace = false);
    QVector<ChromatogramRun> getAllRuns();
    // Desmarca as injecoes escolhidas da amostra para a tecnica/fracao
    // (antes de marcar a nova escolhida) e apaga o trace delas.
    bool clearSelection(int oilId, const QString &technique, const QString &fraction);

    // Transacao unica para a gravacao em lote (dezenas de milhares de
    // INSERT ficam ordens de grandeza mais rapidos numa transacao so).
    bool beginBatch();
    bool commitBatch();
    void rollbackBatch();

    QString lastError() const { return m_lastError; }

private:
    bool execChecked(QSqlQuery &query);
    static ChromatogramRun fromQuery(const QSqlQuery &query, bool withTrace);

    QString m_lastError;
};

#endif // CHROMATOGRAMRUNREPOSITORY_H
