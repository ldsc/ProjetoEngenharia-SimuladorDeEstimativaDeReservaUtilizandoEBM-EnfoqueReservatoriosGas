#ifndef DATABASEPROFILEMANAGER_H
#define DATABASEPROFILEMANAGER_H

#include "DatabaseProfile.h"

#include <QString>
#include <QVector>

// Registra e gerencia os perfis de banco de dados conhecidos (Fase 7).
// Dicionario de classes: Capitulo 4 da monografia; estrutura: uml/classes.puml.
//
// Desenho da Fase 7: cada perfil e um arquivo .db independente, aberto num
// processo separado (main.cpp --database + ManageProfilesDialog, ver
// ui/ManageProfilesDialog.h) - nao ha troca "ao vivo" de banco dentro de
// uma mesma janela. Esta classe so cuida do registro (quais perfis
// existem, onde estao) e das operacoes de criar/importar/exportar/
// remover arquivo - quem efetivamente lanca o novo processo (QProcess::
// startDetached com --database) e o ManageProfilesDialog.
//
// O registro em si (nome de exibicao, caminho, datas) fica num arquivo
// JSON separado - profiles.json em QStandardPaths::AppDataLocation - nunca
// dentro de nenhum .db, pra nao acoplar o registro ao formato/versao de
// schema de um perfil especifico. Cada .db gerido vive numa subpasta
// propria (profiles/) do mesmo AppDataLocation.
//
// lastAccessedAt e definido igual a createdAt na criacao/importacao, e
// atualizado por registrarAcesso() - chamado pelo ManageProfilesDialog
// no momento em que o usuario efetivamente abre um perfil (lanca o novo
// processo com --database), nao antes.
//
// Limitacao conhecida: leitura/gravacao do registro e feita inteira (le
// tudo, modifica em memoria, grava tudo) sem lock entre processos - dois
// processos escrevendo o registro ao mesmo tempo podem se sobrescrever.
// Aceitavel por ora (uso tipico e um usuario, uma acao de perfil por vez);
// revisitar com QLockFile se isso virar problema real.
class DatabaseProfileManager
{
public:
    DatabaseProfileManager();

    // Cria um arquivo .db novo e vazio (schema aplicado via
    // DatabaseManager::createTablesIfNotExist()/enableForeignKeys(), mesma
    // logica de sempre, numa conexao propria e independente - nao mexe na
    // conexao singleton do DatabaseManager::instance() deste processo),
    // dentro da pasta gerida pela aplicacao, e registra a entrada no JSON.
    // Devolve o id do perfil criado, ou string vazia em caso de falha (ver
    // lastError()).
    QString criarPerfil(const QString &nome);

    // Copia caminhoOrigem para dentro da pasta gerida (nao so referencia o
    // caminho original - o arquivo externo pode ser movido ou apagado
    // depois) e registra a entrada no JSON. Devolve o id do perfil
    // importado, ou string vazia em caso de falha.
    QString importarPerfil(const QString &caminhoOrigem, const QString &nome);

    // Copia o .db do perfil identificado por id para caminhoDestino
    // (sobrescreve se ja existir um arquivo la). Nao remove nem altera o
    // perfil gerido.
    bool exportarPerfil(const QString &id, const QString &caminhoDestino);

    // Remove o perfil do registro; se apagarArquivo for true, tambem apaga
    // o arquivo .db gerido (irreversivel).
    bool removerPerfil(const QString &id, bool apagarArquivo);

    // Todos os perfis registrados, na ordem em que estao no JSON.
    QVector<DatabaseProfile> listarPerfis() const;

    // Atualiza lastAccessedAt do perfil para o instante atual. Chamado
    // pelo ManageProfilesDialog quando o usuario abre um perfil (lanca o
    // novo processo) - nao e chamado por nenhum outro metodo desta
    // classe, entao criar/importar nao contam como "acesso" alem da
    // criacao/importacao em si.
    bool registrarAcesso(const QString &id);

    // Ver racional em OilRepository::lastError() - mesmo caso aqui.
    QString lastError() const { return m_lastError; }

private:
    QString registryPath() const;
    QString profilesDir() const;

    QVector<DatabaseProfile> loadRegistry() const;
    bool saveRegistry(const QVector<DatabaseProfile> &profiles) const;

    mutable QString m_lastError;
};

#endif // DATABASEPROFILEMANAGER_H
