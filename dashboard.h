#ifndef DASHBOARD_H
#define DASHBOARD_H

#include <QWidget>

class QLabel;

class Dashboard : public QWidget
{
    Q_OBJECT

public:
    explicit Dashboard(QWidget *parent = nullptr);

    void setScanStatus(const QString &message);

    void setStatistics(int totalFiles,
                       int documents,
                       int images,
                       int videos,
                       int duplicates);

signals:
    void scanFolderRequested();

private:
    QLabel *totalFilesValue;
    QLabel *documentsValue;
    QLabel *imagesValue;
    QLabel *videosValue;
    QLabel *duplicatesValue;
    QLabel *scanStatusValue;
};

#endif // DASHBOARD_H
