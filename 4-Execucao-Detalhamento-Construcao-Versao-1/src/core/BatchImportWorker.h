#ifndef BATCHIMPORTWORKER_H
#define BATCHIMPORTWORKER_H

#include "ChromatogramRun.h"
#include "IntegratedCompound.h"

#include <QObject>
#include <QString>
#include <QVector>
#include <atomic>

// Uma injecao encontrada na pasta: metadados + (so na escolhida) o
// resultado da integracao e o sinal comprimido.
struct ImportedRun
{
    ChromatogramRun run;
    bool skipped = false;     // branco, full scan ou ilegivel - registrado, nao integrado
    bool integrated = false;
    IntegrationResult result;
};

struct ImportedSample
{
    QString code;
    QVector<ImportedRun> runs;
};

struct ImportReport
{
    QVector<ImportedSample> samples;
    int foldersFound = 0;
    int blanks = 0;
    int duplicates = 0;  // copias identicas de uma corrida (outra pasta): so a primeira entra
    bool cancelled = false;
    QStringList messages;
};

// Parte pesada da importacao em lote (leitura dos .D e integracao), feita
// numa QThread separada para a interface nao travar - nao toca no banco
// (a conexao SQLite pertence a thread principal); a gravacao fica com
// ProfileIntegrationService::persist(), chamada depois na thread
// principal com o ImportReport pronto.
//
// Etapas: (1) acha todas as pastas .D (subpastas inclusive) e le os
// metadados - FID inteiro, para a deriva de linha de base; (2) agrupa por
// amostra (SampleNameNormalizer) e tecnica/fracao e escolhe UMA injecao
// por grupo, com o criterio de extrair_cromatogramas.py: ano mais
// recente > (FID) menor deriva de linha de base / (MS) repeticao > maior
// numero de sequencia; (3) integra so as escolhidas.
// Brancos e varreduras completas (full scan) entram so como registro.
class BatchImportWorker : public QObject
{
    Q_OBJECT

public:
    explicit BatchImportWorker(const QString &folder, QObject *parent = nullptr);
    // Varias origens: pastas comuns (varridas com subpastas) ou as proprias
    // pastas .D (ficha da amostra: "Anexar pasta .D" / arquivos do equipamento).
    explicit BatchImportWorker(const QStringList &roots, QObject *parent = nullptr);

    void cancel() { m_cancel = true; }
    const ImportReport &report() const { return m_report; }

public slots:
    void run();

signals:
    void progress(int done, int total, const QString &label);
    void finished();

private:
    void chooseInjections();
    void integrateSelected();

    QStringList m_roots;
    ImportReport m_report;
    std::atomic<bool> m_cancel{false};
};

#endif // BATCHIMPORTWORKER_H
