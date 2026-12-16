#ifndef MERGESERVICE_H
#define MERGESERVICE_H

#include "MergeOilPreview.h"
#include "MergeResult.h"

#include <QList>
#include <QString>
#include <QVector>

class QSqlDatabase;

// Mesclagem seletiva de banco de dados externo (Fase 7) - camada de
// persistencia: abre o .db externo como conexao SQLite secundaria e
// independente (nunca mexe na conexao singleton do DatabaseManager
// deste processo), copia amostras escolhidas - e toda a cascata de
// registros filhos - pro banco atual. Dicionario de classes: Capitulo 4
// da monografia; estrutura: uml/classes.puml.
//
// So a camada de servico por enquanto - nenhuma tela ainda (Planejamento.md,
// Fase 7).
class MergeService
{
public:
    // Le o .db externo em modo somente leitura e devolve um resumo de
    // cada amostra nele - nao altera nada, nem no externo nem no atual.
    // Lista vazia (com lastError() preenchido) se o arquivo nao abrir
    // como SQLite valido.
    QVector<MergeOilPreview> previewOils(const QString &caminhoExterno);

    // Copia as amostras escolhidas (ids do banco EXTERNO, conforme
    // devolvidos por previewOils()) pro banco atual, com toda a cascata
    // de registros filhos (compostos FID/MS, razoes diagnosticas,
    // classificacao, imagens de cromatograma). Nome duplicado no banco
    // atual e renomeado automaticamente ("Nome" -> "Nome (2)", primeiro
    // sufixo livre); createdAt original e' preservado (nao gera um
    // novo). Tudo numa unica transacao no banco atual - qualquer falha
    // (inclusive um id escolhido que nao existe mais no externo) reverte
    // a mesclagem inteira, sem estado parcial.
    MergeResult mergeOils(const QString &caminhoExterno, const QList<int> &idsEscolhidos);

    // Ver racional em OilRepository::lastError() - mesmo caso aqui.
    QString lastError() const { return m_lastError; }

private:
    // Devolve desiredName se nao houver conflito no banco alvo, ou o
    // primeiro "desiredName (N)" livre caso contrario (N comecando em
    // 2). Consulta a conexao alvo diretamente - dentro de uma
    // transacao aberta, enxerga tambem as amostras ja inseridas nesta
    // mesma mesclagem (SQLite ve as proprias escritas nao commitadas).
    QString uniqueName(QSqlDatabase &target, const QString &desiredName);

    mutable QString m_lastError;
};

#endif // MERGESERVICE_H
