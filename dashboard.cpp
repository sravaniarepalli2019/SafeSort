
#include "dashboard.h"

#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QFrame>
#include <QFont>

namespace {

QFrame *createStatCard(const QString &title,
                       const QString &accent,
                       QLabel **valueLabel,
                       QWidget *parent)
{
    auto *card = new QFrame(parent);
    card->setObjectName("statCard");
    card->setStyleSheet(
        QString(
            "QFrame#statCard {"
            " background-color: #202B40;"
            " border: 1px solid #34425B;"
            " border-top: 3px solid %1;"
            " border-radius: 14px;"
            "}"
            "QLabel { background: transparent; border: none; }"
            ).arg(accent)
        );

    auto *layout = new QVBoxLayout(card);
    layout->setContentsMargins(20, 18, 20, 18);
    layout->setSpacing(12);

    auto *titleLabel = new QLabel(title, card);
    titleLabel->setStyleSheet(
        "color: #AAB8CC;"
        "font-size: 14px;"
        "font-weight: 600;"
        );

    *valueLabel = new QLabel("0", card);
    (*valueLabel)->setStyleSheet(
        QString(
            "color: %1;"
            "font-size: 32px;"
            "font-weight: 700;"
            ).arg(accent)
        );

    layout->addWidget(titleLabel);
    layout->addWidget(*valueLabel);
    layout->addStretch();

    card->setMinimumHeight(125);

    return card;
}

}

Dashboard::Dashboard(QWidget *parent)
    : QWidget(parent),
    totalFilesValue(nullptr),
    documentsValue(nullptr),
    imagesValue(nullptr),
    videosValue(nullptr),
    duplicatesValue(nullptr),
    scanStatusValue(nullptr)
{
    setObjectName("dashboardPage");

    setStyleSheet(
        "QWidget#dashboardPage {"
        " background-color: #151B2B;"
        " color: #F4F7FB;"
        "}"
        );

    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(32, 28, 32, 28);
    mainLayout->setSpacing(22);

    // Header
    auto *heading = new QLabel("Dashboard", this);
    heading->setStyleSheet(
        "font-size: 29px;"
        "font-weight: 700;"
        "color: #F4F7FB;"
        );

    auto *subtitle = new QLabel(
        "Monitor your files and keep everything organized.",
        this
        );

    subtitle->setStyleSheet(
        "font-size: 14px;"
        "color: #91A2BC;"
        );

    auto *headerLayout = new QVBoxLayout;
    headerLayout->setSpacing(5);
    headerLayout->addWidget(heading);
    headerLayout->addWidget(subtitle);

    // Scan button
    auto *scanButton = new QPushButton("Scan Folder", this);

    scanButton->setCursor(Qt::PointingHandCursor);
    scanButton->setMinimumHeight(46);
    scanButton->setMinimumWidth(145);

    scanButton->setStyleSheet(
        "QPushButton {"
        " background-color: #3478F6;"
        " color: white;"
        " border: none;"
        " border-radius: 10px;"
        " padding: 0 20px;"
        " font-size: 14px;"
        " font-weight: 700;"
        "}"
        "QPushButton:hover {"
        " background-color: #4A8CFF;"
        "}"
        "QPushButton:pressed {"
        " background-color: #245FCB;"
        "}"
        );

    connect(
        scanButton,
        &QPushButton::clicked,
        this,
        &Dashboard::scanFolderRequested
        );

    auto *topRow = new QHBoxLayout;
    topRow->addLayout(headerLayout);
    topRow->addStretch();
    topRow->addWidget(scanButton, 0, Qt::AlignVCenter);

    // Scan status
    auto *statusCard = new QFrame(this);

    statusCard->setStyleSheet(
        "QFrame {"
        " background-color: #202B40;"
        " border: 1px solid #34425B;"
        " border-radius: 10px;"
        "}"
        );

    auto *statusLayout = new QHBoxLayout(statusCard);
    statusLayout->setContentsMargins(16, 12, 16, 12);

    auto *statusTitle = new QLabel("SCAN STATUS", statusCard);
    statusTitle->setStyleSheet(
        "color: #7EAFFF;"
        "font-size: 11px;"
        "font-weight: 700;"
        "border: none;"
        );

    scanStatusValue = new QLabel("Ready to scan", statusCard);
    scanStatusValue->setStyleSheet(
        "color: #D5DFEF;"
        "font-size: 13px;"
        "border: none;"
        );

    statusLayout->addWidget(statusTitle);
    statusLayout->addSpacing(12);
    statusLayout->addWidget(scanStatusValue);
    statusLayout->addStretch();

    // Statistics heading
    auto *sectionTitle = new QLabel("File Overview", this);

    sectionTitle->setStyleSheet(
        "font-size: 19px;"
        "font-weight: 700;"
        "color: #F4F7FB;"
        );

    // Statistics cards
    auto *cardsGrid = new QGridLayout;

    cardsGrid->setHorizontalSpacing(16);
    cardsGrid->setVerticalSpacing(16);

    cardsGrid->setColumnStretch(0, 1);
    cardsGrid->setColumnStretch(1, 1);
    cardsGrid->setColumnStretch(2, 1);

    cardsGrid->addWidget(
        createStatCard(
            "Total Files",
            "#60A5FA",
            &totalFilesValue,
            this
            ),
        0, 0
        );

    cardsGrid->addWidget(
        createStatCard(
            "Documents",
            "#34D399",
            &documentsValue,
            this
            ),
        0, 1
        );

    cardsGrid->addWidget(
        createStatCard(
            "Images",
            "#A78BFA",
            &imagesValue,
            this
            ),
        0, 2
        );

    cardsGrid->addWidget(
        createStatCard(
            "Videos",
            "#FBBF24",
            &videosValue,
            this
            ),
        1, 0
        );

    cardsGrid->addWidget(
        createStatCard(
            "Duplicate Files",
            "#FB7185",
            &duplicatesValue,
            this
            ),
        1, 1, 1, 2
        );

    // Safety tip
    auto *tipCard = new QFrame(this);

    tipCard->setStyleSheet(
        "QFrame {"
        " background-color: #1D3048;"
        " border: 1px solid #34577D;"
        " border-radius: 12px;"
        "}"
        );

    auto *tipLayout = new QVBoxLayout(tipCard);
    tipLayout->setContentsMargins(20, 17, 20, 17);
    tipLayout->setSpacing(8);

    auto *tipTitle = new QLabel(
        "SafeSort Safety Tip",
        tipCard
        );

    tipTitle->setStyleSheet(
        "font-size: 15px;"
        "font-weight: 700;"
        "color: #75B7FF;"
        "border: none;"
        );

    auto *tipText = new QLabel(
        "Always review selected files and the destination folder "
        "before copying or moving. SafeSort helps protect your "
        "files from accidental overwrites.",
        tipCard
        );

    tipText->setWordWrap(true);

    tipText->setStyleSheet(
        "font-size: 13px;"
        "color: #C3D1E3;"
        "border: none;"
        );

    tipLayout->addWidget(tipTitle);
    tipLayout->addWidget(tipText);

    // Main layout
    mainLayout->addLayout(topRow);
    mainLayout->addWidget(statusCard);
    mainLayout->addWidget(sectionTitle);
    mainLayout->addLayout(cardsGrid);
    mainLayout->addWidget(tipCard);
    mainLayout->addStretch();
}

void Dashboard::setScanStatus(const QString &message)
{
    scanStatusValue->setText(message);
}

void Dashboard::setStatistics(int totalFiles,
                              int documents,
                              int images,
                              int videos,
                              int duplicates)
{
    totalFilesValue->setText(QString::number(totalFiles));
    documentsValue->setText(QString::number(documents));
    imagesValue->setText(QString::number(images));
    videosValue->setText(QString::number(videos));
    duplicatesValue->setText(QString::number(duplicates));
}
