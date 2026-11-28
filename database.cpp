#include "database.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QStandardPaths>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

namespace
{
const QString connectionName = "safesort_connection";

QSqlDatabase database()
{
    if (QSqlDatabase::contains(connectionName))
        return QSqlDatabase::database(connectionName);

    QSqlDatabase db = QSqlDatabase::addDatabase("QSQLITE", connectionName);
    db.setDatabaseName(Database::databaseFilePath());
    return db;
}

void setError(QString *target, const QString &message)
{
    if (target)
        *target = message;
}
}

QString Database::databaseFilePath()
{
    QString appData = QStandardPaths::writableLocation(
        QStandardPaths::AppDataLocation);

    if (appData.isEmpty())
        appData = QDir::homePath() + "/.safesort";

    QDir().mkpath(appData);
    return QDir(appData).filePath("safesort_history.db");
}

bool Database::initialize(QString *errorMessage)
{
    QSqlDatabase db = database();

    if (!db.open()) {
        setError(errorMessage, db.lastError().text());
        return false;
    }

    QSqlQuery query(db);
    const QString createTable = R"(
        CREATE TABLE IF NOT EXISTS operations (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            batch_id TEXT NOT NULL,
            timestamp TEXT NOT NULL,
            action TEXT NOT NULL,
            source_path TEXT NOT NULL,
            destination_path TEXT NOT NULL,
            content_hash TEXT,
            status TEXT NOT NULL DEFAULT 'COMPLETED',
            undone INTEGER NOT NULL DEFAULT 0
        )
    )";

    if (!query.exec(createTable)) {
        setError(errorMessage, query.lastError().text());
        return false;
    }

    if (!query.exec(
            "CREATE INDEX IF NOT EXISTS idx_operations_batch "
            "ON operations(batch_id)")) {
        setError(errorMessage, query.lastError().text());
        return false;
    }

    return true;
}

bool Database::addOperation(
    const QString &batchId,
    const QString &action,
    const QString &sourcePath,
    const QString &destinationPath,
    const QString &contentHash,
    QString *errorMessage)
{
    QSqlDatabase db = database();
    if (!db.isOpen() && !db.open()) {
        setError(errorMessage, db.lastError().text());
        return false;
    }

    QSqlQuery query(db);
    query.prepare(R"(
        INSERT INTO operations
        (batch_id, timestamp, action, source_path, destination_path,
         content_hash, status, undone)
        VALUES
        (:batch_id, :timestamp, :action, :source_path, :destination_path,
         :content_hash, 'COMPLETED', 0)
    )");

    query.bindValue(":batch_id", batchId);
    query.bindValue(":timestamp",
                    QDateTime::currentDateTime().toString(Qt::ISODate));
    query.bindValue(":action", action);
    query.bindValue(":source_path", sourcePath);
    query.bindValue(":destination_path", destinationPath);
    query.bindValue(":content_hash", contentHash);

    if (!query.exec()) {
        setError(errorMessage, query.lastError().text());
        return false;
    }

    return true;
}

QList<QVariantMap> Database::history(QString *errorMessage)
{
    QList<QVariantMap> rows;
    QSqlDatabase db = database();

    if (!db.isOpen() && !db.open()) {
        setError(errorMessage, db.lastError().text());
        return rows;
    }

    QSqlQuery query(db);
    query.prepare(R"(
        SELECT id, batch_id, timestamp, action, source_path,
               destination_path, content_hash, status, undone
        FROM operations
        ORDER BY id DESC
    )");

    if (!query.exec()) {
        setError(errorMessage, query.lastError().text());
        return rows;
    }

    while (query.next()) {
        QVariantMap row;
        row["id"] = query.value("id");
        row["batch_id"] = query.value("batch_id");
        row["timestamp"] = query.value("timestamp");
        row["action"] = query.value("action");
        row["source_path"] = query.value("source_path");
        row["destination_path"] = query.value("destination_path");
        row["content_hash"] = query.value("content_hash");
        row["status"] = query.value("status");
        row["undone"] = query.value("undone");
        rows.append(row);
    }

    return rows;
}

QList<QVariantMap> Database::latestUndoBatch(QString *errorMessage)
{
    QList<QVariantMap> rows;
    QSqlDatabase db = database();

    if (!db.isOpen() && !db.open()) {
        setError(errorMessage, db.lastError().text());
        return rows;
    }

    QSqlQuery latest(db);
    latest.prepare(
        "SELECT batch_id FROM operations "
        "WHERE undone = 0 AND status = 'COMPLETED' "
        "ORDER BY id DESC LIMIT 1");

    if (!latest.exec()) {
        setError(errorMessage, latest.lastError().text());
        return rows;
    }

    if (!latest.next())
        return rows;

    const QString batchId = latest.value(0).toString();

    QSqlQuery query(db);
    query.prepare(R"(
        SELECT id, batch_id, action, source_path, destination_path, content_hash
        FROM operations
        WHERE batch_id = :batch_id AND undone = 0 AND status = 'COMPLETED'
        ORDER BY id DESC
    )");
    query.bindValue(":batch_id", batchId);

    if (!query.exec()) {
        setError(errorMessage, query.lastError().text());
        return rows;
    }

    while (query.next()) {
        QVariantMap row;
        row["id"] = query.value("id");
        row["batch_id"] = query.value("batch_id");
        row["action"] = query.value("action");
        row["source_path"] = query.value("source_path");
        row["destination_path"] = query.value("destination_path");
        row["content_hash"] = query.value("content_hash");
        rows.append(row);
    }

    return rows;
}

bool Database::markUndone(
    const QList<qint64> &operationIds,
    QString *errorMessage)
{
    QSqlDatabase db = database();
    if (!db.isOpen() && !db.open()) {
        setError(errorMessage, db.lastError().text());
        return false;
    }

    if (!db.transaction()) {
        setError(errorMessage, db.lastError().text());
        return false;
    }

    QSqlQuery query(db);
    query.prepare("UPDATE operations SET undone = 1 WHERE id = :id");

    for (qint64 id : operationIds) {
        query.bindValue(":id", id);
        if (!query.exec()) {
            db.rollback();
            setError(errorMessage, query.lastError().text());
            return false;
        }
    }

    if (!db.commit()) {
        setError(errorMessage, db.lastError().text());
        return false;
    }

    return true;
}
