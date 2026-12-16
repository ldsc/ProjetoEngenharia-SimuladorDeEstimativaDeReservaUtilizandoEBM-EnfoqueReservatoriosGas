#ifndef DATABASEBACKUP_H
#define DATABASEBACKUP_H

#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QSqlDatabase>
#include <QSqlQuery>

// Copia do banco antes de operacoes que alteram muitos dados de uma vez
// (migracao, mesclagem, mudanca de tipo em massa). Grava em "backups/" ao
// lado do .db e mantem so as kBackupsKept mais recentes daquele banco.
constexpr int kBackupsKept = 5;

// Precisa ser chamada fora de transacao. Banco em memoria nao tem o que
// copiar e conta como sucesso.
inline bool backupDatabase(const QSqlDatabase &database, const QString &reason)
{
    const QFileInfo source(database.databaseName());
    if (database.databaseName().isEmpty() || database.databaseName() == QLatin1String(":memory:"))
        return true;

    QDir dir(source.absolutePath());
    if (!dir.mkpath(QStringLiteral("backups")) || !dir.cd(QStringLiteral("backups")))
        return false;

    // A data vem antes do motivo no nome: ordem alfabetica = ordem de criacao.
    const QString prefix = source.completeBaseName() + QStringLiteral(".backup-");
    QString target = dir.filePath(prefix
        + QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd-HHmmss-zzz"))
        + QLatin1Char('-') + reason + QStringLiteral(".db"));
    QSqlQuery query(database);
    if (!query.exec(QStringLiteral("VACUUM INTO '%1';").arg(QString(target).replace(QLatin1Char('\''), QLatin1String("''")))))
        return false;

    const QStringList copies = dir.entryList({prefix + QStringLiteral("*.db")}, QDir::Files, QDir::Name);
    for (int i = 0; i < copies.size() - kBackupsKept; ++i)
        dir.remove(copies.at(i));
    return true;
}

inline QString backupFailureMessage()
{
    return QCoreApplication::translate("DatabaseBackup",
        "Não foi possível criar a cópia de segurança do banco. Nada foi alterado. "
        "Verifique o espaço em disco e a permissão da pasta.");
}

#endif // DATABASEBACKUP_H
