#ifndef DATABASE_H
#define DATABASE_H

#include <QString>
#include <QVariantMap>
#include <QList>

class Database
{
public:
    static bool initialize(QString *errorMessage = nullptr);

    static bool addOperation(
        const QString &batchId,
        const QString &action,
        const QString &sourcePath,
        const QString &destinationPath,
        const QString &contentHash,
        QString *errorMessage = nullptr);

    static QList<QVariantMap> history(QString *errorMessage = nullptr);

    static QList<QVariantMap> latestUndoBatch(QString *errorMessage = nullptr);

    static bool markUndone(
        const QList<qint64> &operationIds,
        QString *errorMessage = nullptr);

    static QString databaseFilePath();
};

#endif
