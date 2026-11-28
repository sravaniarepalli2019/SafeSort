#ifndef SCANNER_H
#define SCANNER_H

#include <QThread>
#include <QVariantMap>
#include <QAtomicInt>

class Scanner : public QThread
{
    Q_OBJECT
public:
    explicit Scanner(const QString &rootFolder, QObject *parent = nullptr);
    void cancel();

signals:
    void progressChanged(int percent, const QString &message);
    void scanCompleted(const QVariantMap &result);

protected:
    void run() override;

private:
    QString m_rootFolder;
    QAtomicInt m_cancelled{0};
};

#endif
