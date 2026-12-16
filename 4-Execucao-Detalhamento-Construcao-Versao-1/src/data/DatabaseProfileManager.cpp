#include "DatabaseProfileManager.h"

#include "DatabaseManager.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QStandardPaths>
#include <QUuid>

#include <algorithm>

namespace {
QJsonObject profileToJson(const DatabaseProfile &profile)
{
    QJsonObject obj;
    obj[QStringLiteral("id")] = profile.id;
    obj[QStringLiteral("name")] = profile.name;
    obj[QStringLiteral("path")] = profile.path;
    obj[QStringLiteral("createdAt")] = profile.createdAt.toString(Qt::ISODate);
    obj[QStringLiteral("lastAccessedAt")] = profile.lastAccessedAt.toString(Qt::ISODate);
    return obj;
}

DatabaseProfile profileFromJson(const QJsonObject &obj)
{
    DatabaseProfile profile;
    profile.id = obj.value(QStringLiteral("id")).toString();
    profile.name = obj.value(QStringLiteral("name")).toString();
    profile.path = obj.value(QStringLiteral("path")).toString();
    profile.createdAt = QDateTime::fromString(obj.value(QStringLiteral("createdAt")).toString(), Qt::ISODate);
    profile.lastAccessedAt = QDateTime::fromString(obj.value(QStringLiteral("lastAccessedAt")).toString(), Qt::ISODate);
    return profile;
}
}

DatabaseProfileManager::DatabaseProfileManager() = default;

QString DatabaseProfileManager::registryPath() const
{
    const QString dataDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    return dataDir + QStringLiteral("/profiles.json");
}

QString DatabaseProfileManager::profilesDir() const
{
    const QString dataDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    return dataDir + QStringLiteral("/profiles");
}

QVector<DatabaseProfile> DatabaseProfileManager::loadRegistry() const
{
    QVector<DatabaseProfile> profiles;

    QFile file(registryPath());
    if (!file.exists()) {
        // Primeiro perfil ainda nao foi criado - registro vazio, nao e erro.
        return profiles;
    }

    if (!file.open(QIODevice::ReadOnly)) {
        m_lastError = file.errorString();
        return profiles;
    }

    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    file.close();
    if (!doc.isArray())
        return profiles;

    const QJsonArray array = doc.array();
    profiles.reserve(array.size());
    for (const QJsonValue &value : array)
        profiles.append(profileFromJson(value.toObject()));

    return profiles;
}

bool DatabaseProfileManager::saveRegistry(const QVector<DatabaseProfile> &profiles) const
{
    const QString dataDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dataDir);

    QJsonArray array;
    for (const DatabaseProfile &profile : profiles)
        array.append(profileToJson(profile));

    QFile file(registryPath());
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        m_lastError = file.errorString();
        return false;
    }

    file.write(QJsonDocument(array).toJson(QJsonDocument::Indented));
    m_lastError.clear();
    return true;
}

QString DatabaseProfileManager::criarPerfil(const QString &nome)
{
    QDir().mkpath(profilesDir());

    const QString id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    const QString path = profilesDir() + QStringLiteral("/") + id + QStringLiteral(".db");
    const QString connectionName = QStringLiteral("profile_create_") + id;

    {
        QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), connectionName);
        db.setDatabaseName(path);

        if (!db.open()) {
            m_lastError = db.lastError().text();
            QSqlDatabase::removeDatabase(connectionName);
            return QString();
        }

        // Mesma logica de schema do DatabaseManager (metodos estaticos
        // reaproveitados de proposito), aplicada nesta conexao propria -
        // nao toca na conexao singleton do banco que este processo
        // abriu via --database/padrao. migrateIfNeeded() roda ANTES de
        // createTablesIfNotExist() (mesma ordem do DatabaseManager::
        // initialize()) - e o arquivo esta recem-criado/vazio, entao ela
        // so marca user_version = versao atual direto, sem tentar migrar
        // nada (nao ha tabela ainda pra decidir "legado").
        bool ok = DatabaseManager::enableForeignKeys(db)
            && DatabaseManager::migrateIfNeeded(db, &m_lastError)
            && DatabaseManager::createTablesIfNotExist(db);
        db.close();
        if (!ok) {
            QSqlDatabase::removeDatabase(connectionName);
            QFile::remove(path);
            if (m_lastError.isEmpty())
                m_lastError = QCoreApplication::translate("DatabaseProfileManager",
                    "Falha ao aplicar o schema no novo perfil.");
            return QString();
        }
    }
    QSqlDatabase::removeDatabase(connectionName);

    DatabaseProfile profile;
    profile.id = id;
    profile.name = nome;
    profile.path = path;
    profile.createdAt = QDateTime::currentDateTime();
    profile.lastAccessedAt = profile.createdAt;

    QVector<DatabaseProfile> profiles = loadRegistry();
    profiles.append(profile);
    if (!saveRegistry(profiles)) {
        QFile::remove(path);
        return QString();
    }

    return id;
}

QString DatabaseProfileManager::importarPerfil(const QString &caminhoOrigem, const QString &nome)
{
    const QFileInfo srcInfo(caminhoOrigem);
    if (!srcInfo.exists() || !srcInfo.isFile()) {
        m_lastError = QCoreApplication::translate("DatabaseProfileManager",
            "Arquivo de origem nao encontrado: ") + caminhoOrigem;
        return QString();
    }

    QDir().mkpath(profilesDir());

    const QString id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    const QString path = profilesDir() + QStringLiteral("/") + id + QStringLiteral(".db");

    if (!QFile::copy(caminhoOrigem, path)) {
        m_lastError = QCoreApplication::translate("DatabaseProfileManager",
            "Falha ao copiar o arquivo de origem para a pasta gerida.");
        return QString();
    }

    // Checagem minima de que o arquivo copiado e mesmo um banco SQLite
    // legivel - QSqlDatabase::open() sozinho nao garante isso (SQLite abre
    // preguicosamente, so falha na primeira consulta real). Em seguida,
    // migrateIfNeeded()/createTablesIfNotExist() garantem que o banco
    // importado fica no schema atual - recusa (sem apagar nada do
    // arquivo original, so o descarta da pasta gerida) se for de uma
    // versao futura que este programa nao entende.
    const QString connectionName = QStringLiteral("profile_import_") + id;
    bool valid;
    QString schemaError;
    {
        QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), connectionName);
        db.setDatabaseName(path);
        valid = db.open();
        if (valid) {
            QSqlQuery query(db);
            valid = query.exec(QStringLiteral("SELECT count(*) FROM sqlite_master;"));
        }
        if (valid) {
            valid = DatabaseManager::migrateIfNeeded(db, &schemaError)
                && DatabaseManager::createTablesIfNotExist(db);
        }
        db.close();
    }
    QSqlDatabase::removeDatabase(connectionName);

    if (!valid) {
        QFile::remove(path);
        // Este literal nao estava na lista original da auditoria do Padrao 1
        // (Fase 11, Planejamento.md) - so apareceu ao reler o arquivo pra
        // aplicar a correcao (fora do padrao "m_lastError = QStringLiteral"
        // direto, estava atras do ternario). Corrigido junto.
        m_lastError = !schemaError.isEmpty() ? schemaError
            : QCoreApplication::translate("DatabaseProfileManager",
                  "Arquivo de origem nao e um banco SQLite valido.");
        return QString();
    }

    DatabaseProfile profile;
    profile.id = id;
    profile.name = nome;
    profile.path = path;
    profile.createdAt = QDateTime::currentDateTime();
    profile.lastAccessedAt = profile.createdAt;

    QVector<DatabaseProfile> profiles = loadRegistry();
    profiles.append(profile);
    if (!saveRegistry(profiles)) {
        QFile::remove(path);
        return QString();
    }

    return id;
}

bool DatabaseProfileManager::exportarPerfil(const QString &id, const QString &caminhoDestino)
{
    const QVector<DatabaseProfile> profiles = loadRegistry();
    const auto it = std::find_if(profiles.begin(), profiles.end(),
        [&id](const DatabaseProfile &profile) { return profile.id == id; });
    if (it == profiles.end()) {
        m_lastError = QCoreApplication::translate("DatabaseProfileManager", "Perfil nao encontrado: ") + id;
        return false;
    }

    if (QFile::exists(caminhoDestino) && !QFile::remove(caminhoDestino)) {
        m_lastError = QCoreApplication::translate("DatabaseProfileManager",
            "Nao foi possivel sobrescrever o destino: ") + caminhoDestino;
        return false;
    }

    if (!QFile::copy(it->path, caminhoDestino)) {
        m_lastError = QCoreApplication::translate("DatabaseProfileManager",
            "Falha ao copiar o perfil para o destino.");
        return false;
    }

    m_lastError.clear();
    return true;
}

bool DatabaseProfileManager::removerPerfil(const QString &id, bool apagarArquivo)
{
    QVector<DatabaseProfile> profiles = loadRegistry();
    const auto it = std::find_if(profiles.begin(), profiles.end(),
        [&id](const DatabaseProfile &profile) { return profile.id == id; });
    if (it == profiles.end()) {
        m_lastError = QCoreApplication::translate("DatabaseProfileManager", "Perfil nao encontrado: ") + id;
        return false;
    }

    const QString path = it->path;
    profiles.erase(it);

    if (!saveRegistry(profiles))
        return false;

    if (apagarArquivo && !QFile::remove(path)) {
        m_lastError = QCoreApplication::translate("DatabaseProfileManager",
            "Perfil removido do registro, mas falha ao apagar o arquivo: ") + path;
        return false;
    }

    m_lastError.clear();
    return true;
}

QVector<DatabaseProfile> DatabaseProfileManager::listarPerfis() const
{
    return loadRegistry();
}

bool DatabaseProfileManager::registrarAcesso(const QString &id)
{
    QVector<DatabaseProfile> profiles = loadRegistry();
    const auto it = std::find_if(profiles.begin(), profiles.end(),
        [&id](const DatabaseProfile &profile) { return profile.id == id; });
    if (it == profiles.end()) {
        m_lastError = QCoreApplication::translate("DatabaseProfileManager", "Perfil nao encontrado: ") + id;
        return false;
    }

    it->lastAccessedAt = QDateTime::currentDateTime();
    return saveRegistry(profiles);
}
