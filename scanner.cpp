
#include "scanner.h"

#include <QDirIterator>
#include <QFileInfo>
#include <QFile>
#include <QCryptographicHash>
#include <QHash>
#include <QVariantList>
#include <QVariantMap>

Scanner::Scanner(const QString &rootFolder, QObject *parent)
    : QThread(parent), m_rootFolder(rootFolder)
{
}

void Scanner::cancel()
{
    m_cancelled.storeRelease(1);
}

void Scanner::run()
{
    QVariantMap result;
    QVariantList files;

    QHash<qint64, QStringList> pathsBySize;

    int documents = 0;
    int images = 0;
    int videos = 0;
    int other = 0;

    // --------------------------------------------------
    // STEP 1: Discover files
    // --------------------------------------------------

    QDirIterator iterator(
        m_rootFolder,
        QDir::Files | QDir::NoDotAndDotDot,
        QDirIterator::Subdirectories
        );

    while (iterator.hasNext()) {

        if (m_cancelled.loadAcquire()) {
            result.insert("cancelled", true);
            emit scanCompleted(result);
            return;
        }

        const QFileInfo info(iterator.next());

        QVariantMap item;

        item.insert("path", info.absoluteFilePath());
        item.insert("name", info.fileName());
        item.insert("folder", info.absolutePath());
        item.insert("size", info.size());

        const QString ext = info.suffix().toLower();

        QString category = "Other Files";

        if (QStringList{
                "pdf", "doc", "docx", "txt", "rtf",
                "xls", "xlsx", "ppt", "pptx", "csv"
            }.contains(ext)) {

            category = "Documents";
            ++documents;
        }
        else if (QStringList{
                     "jpg", "jpeg", "png", "gif", "bmp",
                     "webp", "svg", "tiff", "ico"
                 }.contains(ext)) {

            category = "Images";
            ++images;
        }
        else if (QStringList{
                     "mp4", "mkv", "avi", "mov", "wmv",
                     "flv", "webm", "mpeg", "3gp"
                 }.contains(ext)) {

            category = "Videos";
            ++videos;
        }
        else {
            ++other;
        }

        item.insert("category", category);

        files.append(item);

        pathsBySize[info.size()].append(info.absoluteFilePath());

        // Update progress every 25 files
        if (files.size() % 25 == 0) {

            const int discoveryProgress =
                qMin(10, static_cast<int>(files.size() / 25));

            emit progressChanged(
                discoveryProgress,
                QString("Discovering files... %1 found")
                    .arg(files.size())
                );
        }
    }

    if (m_cancelled.loadAcquire()) {
        result.insert("cancelled", true);
        emit scanCompleted(result);
        return;
    }

    emit progressChanged(
        10,
        QString("Found %1 files. Preparing duplicate check...")
            .arg(files.size())
        );

    // --------------------------------------------------
    // STEP 2: Identify files that need hash checking
    // --------------------------------------------------

    QHash<QString, int> hashCounts;
    QHash<QString, QString> hashes;

    int hashableCount = 0;

    for (auto it = pathsBySize.cbegin();
         it != pathsBySize.cend(); ++it) {

        if (it.value().size() > 1) {
            hashableCount += it.value().size();
        }
    }

    int hashed = 0;

    // --------------------------------------------------
    // STEP 3: Calculate SHA-256 hashes
    // --------------------------------------------------

    for (auto it = pathsBySize.cbegin();
         it != pathsBySize.cend(); ++it) {

        if (it.value().size() < 2) {
            continue;
        }

        for (const QString &path : it.value()) {

            if (m_cancelled.loadAcquire()) {
                result.insert("cancelled", true);
                emit scanCompleted(result);
                return;
            }

            QString hashValue;

            QFile file(path);

            if (file.open(QIODevice::ReadOnly)) {

                QCryptographicHash hash(
                    QCryptographicHash::Sha256
                    );

                while (!file.atEnd()) {

                    if (m_cancelled.loadAcquire()) {
                        result.insert("cancelled", true);
                        emit scanCompleted(result);
                        return;
                    }

                    const QByteArray chunk =
                        file.read(1024 * 1024);

                    if (chunk.isEmpty() &&
                        file.error() != QFileDevice::NoError) {
                        break;
                    }

                    hash.addData(chunk);
                }

                if (file.error() == QFileDevice::NoError) {
                    hashValue =
                        QString::fromLatin1(hash.result().toHex());
                }
            }

            hashes.insert(path, hashValue);

            if (!hashValue.isEmpty()) {
                ++hashCounts[hashValue];
            }

            ++hashed;

            // Update progress every 5 files
            if (hashed % 5 == 0 ||
                hashed == hashableCount) {

                const int pct = hashableCount
                                    ? 10 + (hashed * 85 / hashableCount)
                                    : 95;

                emit progressChanged(
                    pct,
                    QString("Checking duplicates: %1 of %2")
                        .arg(hashed)
                        .arg(hashableCount)
                    );
            }
        }
    }

    if (hashableCount == 0) {

        emit progressChanged(
            95,
            "No same-size files found. Finalizing scan..."
            );
    }

    // --------------------------------------------------
    // STEP 4: Identify duplicate groups
    // --------------------------------------------------

    QVariantList completed;

    QHash<QString, int> groupIds;
    QHash<QString, int> seen;

    int nextGroup = 1;
    int duplicateCount = 0;
    int hashErrors = 0;

    int processed = 0;

    for (const QVariant &value : files) {

        if (m_cancelled.loadAcquire()) {
            result.insert("cancelled", true);
            emit scanCompleted(result);
            return;
        }

        QVariantMap item = value.toMap();

        const QString path =
            item.value("path").toString();

        const QString hash =
            hashes.value(path);

        QString status = "Not checked";
        QString group = "-";

        if (hashes.contains(path)) {

            if (hash.isEmpty()) {

                status = "Could not check";
                ++hashErrors;
            }
            else if (hashCounts.value(hash) > 1) {

                if (!groupIds.contains(hash)) {
                    groupIds.insert(hash, nextGroup++);
                }

                group = QString("Group %1")
                            .arg(groupIds.value(hash));

                status = seen.value(hash) == 0
                             ? "Original Copy"
                             : "Duplicate Copy";

                seen[hash] = seen.value(hash) + 1;

                ++duplicateCount;
            }
            else {

                status = "Unique";
            }
        }

        item.insert("hash", hash);
        item.insert("duplicateStatus", status);
        item.insert("duplicateGroup", group);

        completed.append(item);

        ++processed;

        // Update progress every 25 files
        if (processed % 25 == 0 ||
            processed == files.size()) {

            const int percent = files.isEmpty()
            ? 99
            : 95 + (processed * 4 / files.size());

            emit progressChanged(
                percent,
                QString("Finalizing scan: %1 of %2 files")
                    .arg(processed)
                    .arg(files.size())
                );
        }
    }

    // --------------------------------------------------
    // STEP 5: Prepare final scan results
    // --------------------------------------------------

    result.insert("cancelled", false);

    result.insert("files", completed);

    result.insert("documents", documents);
    result.insert("images", images);
    result.insert("videos", videos);
    result.insert("other", other);

    result.insert("duplicates", duplicateCount);
    result.insert("hashErrors", hashErrors);

    // --------------------------------------------------
    // STEP 6: Complete scan
    // --------------------------------------------------

    emit progressChanged(
        100,
        "Scan completed"
        );

    emit scanCompleted(result);
}
