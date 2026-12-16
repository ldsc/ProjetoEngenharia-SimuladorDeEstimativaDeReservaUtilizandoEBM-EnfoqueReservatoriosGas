// Tabelas do schema v5 (importacao de cromatogramas em lote, grupos de
// amostras e fotos) de DatabaseManager. Separado de DatabaseManager.cpp
// so por tamanho de arquivo (convencoes do projeto: ~150 linhas).
#include "DatabaseManager.h"

#include <QDebug>
#include <QSqlError>
#include <QSqlQuery>

bool DatabaseManager::createLabTables(QSqlDatabase &database)
{
    // Uma linha por injecao (.D) encontrada na pasta do equipamento, com os
    // metadados que o proprio ChemStation grava (operador, data, metodo) -
    // amostras antigas nao tem planilha, isto e' o registro delas.
    // is_selected = a injecao escolhida para a amostra (uma por tecnica/
    // fracao); so ela tem trace (sinal comprimido, para os graficos de
    // cromatograma - o .db continua portatil, sem caminho externo).
    // UNIQUE (technique, file_name, acquired_at): reimportar a mesma pasta
    // atualiza em vez de duplicar.
    static const QStringList kStatements = {
        QStringLiteral(
            "CREATE TABLE IF NOT EXISTS chromatogram_runs ("
            "    id INTEGER PRIMARY KEY AUTOINCREMENT,"
            "    oil_id INTEGER NOT NULL,"
            "    technique TEXT NOT NULL,"
            "    fraction TEXT,"
            "    file_name TEXT NOT NULL,"
            "    source_path TEXT,"
            "    sample_name TEXT,"
            "    operator TEXT,"
            "    acquired_at TEXT,"
            "    analysis_year INTEGER,"
            "    method TEXT,"
            "    instrument TEXT,"
            "    baseline_drift REAL,"
            "    is_selected INTEGER NOT NULL DEFAULT 0,"
            "    integrated_at TEXT,"
            "    notes TEXT,"
            "    trace BLOB,"
            "    FOREIGN KEY (oil_id) REFERENCES oils(id) ON DELETE CASCADE"
            ");"),
        QStringLiteral("CREATE UNIQUE INDEX IF NOT EXISTS idx_chromatogram_runs_file "
                       "ON chromatogram_runs (technique, file_name, acquired_at);"),
        QStringLiteral("CREATE INDEX IF NOT EXISTS idx_chromatogram_runs_oil_id ON chromatogram_runs (oil_id);"),
        // Grupos de amostras (ex.: "Grupo A", "Referencias Campos") - base
        // da cor e da selecao em todos os graficos. is_reference: desenhado
        // em preto tracejado, como os oleos de referencia no artigo.
        QStringLiteral(
            "CREATE TABLE IF NOT EXISTS sample_groups ("
            "    id INTEGER PRIMARY KEY AUTOINCREMENT,"
            "    name TEXT NOT NULL UNIQUE,"
            "    color TEXT NOT NULL,"
            "    is_reference INTEGER NOT NULL DEFAULT 0,"
            "    position INTEGER NOT NULL DEFAULT 0"
            ");"),
        QStringLiteral(
            "CREATE TABLE IF NOT EXISTS sample_group_members ("
            "    group_id INTEGER NOT NULL,"
            "    oil_id INTEGER NOT NULL,"
            "    PRIMARY KEY (group_id, oil_id),"
            "    FOREIGN KEY (group_id) REFERENCES sample_groups(id) ON DELETE CASCADE,"
            "    FOREIGN KEY (oil_id) REFERENCES oils(id) ON DELETE CASCADE"
            ");"),
        // Fotos de campo/amostra - BLOB, mesmo motivo dos cromatogramas.
        QStringLiteral(
            "CREATE TABLE IF NOT EXISTS oil_photos ("
            "    id INTEGER PRIMARY KEY AUTOINCREMENT,"
            "    oil_id INTEGER NOT NULL,"
            "    image BLOB NOT NULL,"
            "    caption TEXT,"
            "    created_at TEXT,"
            "    FOREIGN KEY (oil_id) REFERENCES oils(id) ON DELETE CASCADE"
            ");"),
        QStringLiteral("CREATE INDEX IF NOT EXISTS idx_oil_photos_oil_id ON oil_photos (oil_id);"),
    };
    QSqlQuery query(database);
    for (const QString &sql : kStatements) {
        if (!query.exec(sql)) {
            qWarning() << "DatabaseManager: falha ao criar tabela do v5 -" << query.lastError().text();
            return false;
        }
    }
    return true;
}
