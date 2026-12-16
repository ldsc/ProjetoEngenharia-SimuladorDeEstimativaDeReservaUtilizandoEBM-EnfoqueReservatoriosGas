#ifndef DATABASEMANAGER_H
#define DATABASEMANAGER_H

#include <QSqlDatabase>
#include <QString>

// Gerenciador da conexao com o banco de dados SQLite, unico compartilhado
// por toda a aplicacao (singleton). Dicionario de classes: Capitulo 4 da
// monografia; estrutura: uml/classes.puml.
//
// As classes de persistencia (OilRepository, GeochemistryRepository) usam
// getDatabase() para montar suas proprias QSqlQuery - o DatabaseManager nao
// executa SQL de dominio, so abre a conexao e garante o schema.
class DatabaseManager
{
public:
    static DatabaseManager &instance();

    DatabaseManager(const DatabaseManager &) = delete;
    DatabaseManager &operator=(const DatabaseManager &) = delete;

    // Abre a conexao com o arquivo de banco em dbPath e cria as tabelas
    // necessarias caso ainda nao existam. Idempotente: chamadas repetidas
    // com uma conexao ja aberta apenas retornam true.
    bool initialize(const QString &dbPath);

    // Fecha a conexao ativa e libera o nome de conexao (QSqlDatabase::
    // removeDatabase()) - depois de close(), initialize(outroPath) pode
    // ser chamado de novo pra trocar de banco em tempo de execucao (Fase
    // 9, menu Arquivo). Sem liberar o nome, um novo addDatabase() com o
    // mesmo nome so geraria aviso de conexao duplicada.
    void close();

    // Conexao ativa, para uso pelas classes de persistencia.
    QSqlDatabase getDatabase() const;

    bool isConnected() const;

    // Cria as tabelas do banco (oils, compound_measurements, oil_ratios)
    // caso ainda nao existam. Schema completo desde a v1 - ver
    // convencoes do projeto/Planejamento.md: tabelas de perfil geoquimico e cascade
    // delete ja entram aqui, mesmo antes de existirem as classes C++
    // correspondentes.
    //
    // Estaticos e recebem a conexao explicitamente (nao usam m_database)
    // para poderem ser reaproveitados por qualquer QSqlDatabase - e o caso
    // do DatabaseProfileManager (Fase 7), que aplica o mesmo schema num
    // arquivo .db novo/importado sem mexer na conexao singleton deste
    // DatabaseManager.
    static bool createTablesIfNotExist(QSqlDatabase &database);

    // SQLite mantem foreign keys desligadas por padrao em cada conexao -
    // precisa ser reativado a cada abertura para o ON DELETE CASCADE do
    // schema funcionar.
    static bool enableForeignKeys(QSqlDatabase &database);

    // Versao atual do schema, guardada no proprio arquivo via
    // `PRAGMA user_version` (inteiro no cabecalho do SQLite, sem tabela
    // extra). O schema que ja existia antes desta convencao - todas as
    // tabelas de createTablesIfNotExist() tal como estao hoje - e a
    // baseline "versao 1", nao "versao 0" (ver migrateIfNeeded()).
    //
    // Convencao (registrada tambem em BDLGQF_Planejamento.md): qualquer
    // mudanca de schema real daqui pra frente incrementa este numero E
    // ganha um "case" correspondente em runMigrationStep().
    //
    // v2 (correcao do achado C3 da auditoria): oil_ratios ganhou indice
    // UNIQUE em (oil_id, formula). Antes disso saveRatio() era INSERT
    // puro e recalcular uma razao empilhava uma linha nova; como todo
    // consumidor le ORDER BY id e fica com a primeira, o valor ANTIGO e'
    // que continuava valendo em PCA/dendrograma/RSD. O passo 1->2
    // deduplica antes de criar o indice - ver runMigrationStep().
    //
    // v3 (achado M2 da auditoria): indice em compound_measurements(oil_id).
    // Toda leitura de compostos filtra por oil_id (getCompoundsByOil,
    // MergeService, e o ON DELETE CASCADE ao excluir amostra) e sem indice
    // cada uma varria a tabela inteira. oil_ratios nao precisa de um
    // proprio: oil_id e' a coluna lider do UNIQUE (oil_id, formula) da v2.
    //
    // v4 (achado C2 da auditoria): oils ganhou CHECK de dominio em type e
    // status (listas de Oil::validTypes()/validStatuses()). SQLite nao tem
    // ALTER TABLE ADD CONSTRAINT, entao o passo 3->4 reconstroi a tabela -
    // e recusa migrar, listando as amostras, se alguma ja estiver fora do
    // dominio (nenhum valor substituto e' escolhido automaticamente).
    // v5: Oil::validTypes() ganhou Combustivel/Rocha geradora/Outro - o
    // passo 4->5 reconstroi oils com o CHECK novo (mesmo procedimento do
    // 3->4). As tabelas novas do v5 (chromatogram_runs, sample_groups,
    // sample_group_members, oil_photos) sao so CREATE IF NOT EXISTS em
    // createLabTables(), que roda depois da migracao em todo banco.
    //
    // v6: "Natural" virou "Oleo cru" e entrou "Desemulsificante" em
    // Oil::validTypes(). O passo 5->6 reconstroi oils (mesmo procedimento) e
    // renomeia as linhas antigas no INSERT ... SELECT. A renomeacao vale
    // tambem nos passos 3->4 e 4->5, para bancos antigos migrarem direto.
    static constexpr int kCurrentSchemaVersion = 6;

    // Le PRAGMA user_version de database e reconcilia com
    // kCurrentSchemaVersion:
    //   - 0 e as tabelas ja existem (banco legado, nunca marcado): so
    //     marca user_version = 1, nao roda migracao nenhuma, nao toca em
    //     dado.
    //   - 0 e as tabelas NAO existem (banco novo de verdade - quem chamou
    //     ainda vai rodar createTablesIfNotExist(), que ja cria o schema
    //     atual): marca direto user_version = kCurrentSchemaVersion.
    //     Sem essa distincao, um banco novo seria tratado como "legado
    //     v1" e os passos de migracao futuros (1->2 etc.) rodariam em
    //     cima de tabelas que ja nasceram com a estrutura mais nova.
    //   - igual a kCurrentSchemaVersion: nada a fazer.
    //   - menor que kCurrentSchemaVersion: roda cada passo pendente em
    //     sequencia (runMigrationStep()), cada um na propria transacao -
    //     so avanca user_version depois do commit daquele passo. Qualquer
    //     falha reverte a transacao daquele passo e para (sem deixar
    //     user_version marcado como se tivesse migrado).
    //   - maior que kCurrentSchemaVersion (arquivo criado por uma versao
    //     futura do programa): recusa, devolve erro claro em
    //     errorMessage, nunca tenta prosseguir.
    // Precisa de uma conexao gravavel (roda PRAGMA user_version = N e,
    // se necessario, DDL de migracao) - para conexoes somente leitura a
    // arquivos externos, ver checkSchemaVersionReadOnly().
    static bool migrateIfNeeded(QSqlDatabase &database, QString *errorMessage = nullptr);

    // Mesma checagem de compatibilidade de migrateIfNeeded(), mas sem
    // escrever nada - para conexoes abertas com QSQLITE_OPEN_READONLY
    // (MergeService, que le um .db externo sem nunca poder alterá-lo).
    // So recusa se o arquivo for de uma versao mais nova que este
    // programa entende; nao tenta migrar nada (nao pode escrever).
    static bool checkSchemaVersionReadOnly(QSqlDatabase &database, QString *errorMessage = nullptr);

    // Ver racional em OilRepository::lastError() - mesmo caso aqui. Cobre
    // falhas de initialize() (abertura, migracao, criacao de schema).
    QString lastError() const { return m_lastError; }

    // Caminho do banco aberto explicitamente pelo usuario mais recente
    // (Arquivo > Abrir/Novo banco de dados..., ou Gerenciar Perfis >
    // Abrir), persistido via QSettings - main.cpp usa como fallback
    // quando nenhum --database e passado. Sem isso, MainWindow::
    // switchDatabase() (MainWindowMenuBar.cpp) trocava a conexao e
    // mandava "reinicie o programa para carregar os novos dados", mas o
    // caminho escolhido nunca ficava salvo em lugar nenhum - reiniciar de
    // verdade sempre voltava pro caminho padrao fixo (AppDataLocation),
    // nunca pro banco que o usuario tinha acabado de escolher (bug real,
    // achado ao investigar maquina nova sem banco - Planejamento.md).
    static QString lastUsedPath();
    static void setLastUsedPath(const QString &path);

    // "Nao perguntar novamente" do FirstRunDialog (main.cpp mostra so
    // quando lastUsedPath() esta vazio/aponta pra um arquivo que sumiu -
    // ver main.cpp). false por padrao (default do value() abaixo) - com
    // isso ausente do QSettings na primeira execucao real, o dialogo
    // aparece; uma vez marcado, fica assim ate o usuario reativar (menu
    // Configuracoes, mesmo padrao de kShowWelcomeKey em MainWindow.h).
    static bool skipFirstRunDialog();
    static void setSkipFirstRunDialog(bool skip);

private:
    DatabaseManager() = default;
    ~DatabaseManager() = default;

    // Aplica o passo de migracao de fromVersion pra fromVersion+1 dentro
    // da transacao ja aberta por migrateIfNeeded() (nao abre/fecha
    // transacao propria). A versao 1 e a baseline; quando
    // kCurrentSchemaVersion subir, adicione um "case fromVersion:" aqui
    // com o DDL/DML daquele passo especifico.
    //   case 1: 1 -> 2, deduplica oil_ratios e cria o indice UNIQUE em
    //           (oil_id, formula) - achado C3 da auditoria.
    //   case 2: 2 -> 3, indice em compound_measurements(oil_id) - achado M2.
    //   case 3: 3 -> 4, CHECK de dominio em oils.type/status - achado C2.
    static bool runMigrationStep(QSqlDatabase &database, int fromVersion, QString *stepError);

    // Passo 1 -> 2: deduplica oil_ratios e cria o indice UNIQUE em
    // (oil_id, formula). Separado de runMigrationStep() so pra manter o
    // switch legivel conforme novos passos forem entrando.
    static bool migrateV1ToV2(QSqlDatabase &database, QString *stepError);

    // Passo 2 -> 3: cria o indice em compound_measurements(oil_id).
    static bool migrateV2ToV3(QSqlDatabase &database, QString *stepError);

    // Passo 3 -> 4: reconstroi oils com o CHECK de dominio em type/status
    // (DatabaseManagerOilsDomain.cpp). Exige foreign_keys OFF - garantido
    // por migrateIfNeeded() e conferido pelo proprio passo.
    static bool migrateV3ToV4(QSqlDatabase &database, QString *stepError);

    // DDL de oils (CREATE TABLE IF NOT EXISTS <tableName>) com o CHECK de
    // dominio gerado a partir de Oil::validTypes()/validStatuses() - unica
    // definicao da tabela, usada por createTablesIfNotExist() e pela
    // tabela nova do passo 3->4.
    static QString oilsTableSql(const QString &tableName);

    // Tabelas da importacao de cromatogramas, grupos de amostras e fotos
    // (schema v5) - DatabaseManagerLabTables.cpp.
    static bool createLabTables(QSqlDatabase &database);

    QSqlDatabase m_database;
    bool m_initialized = false;
    mutable QString m_lastError;
};

#endif // DATABASEMANAGER_H
