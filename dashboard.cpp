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
        "QFrame#statCard { background-color: #202A3B; border: 1px solid #303D52; border-radius: 14px; }"
        "QLabel { background: transparent; border: none; }"
        );

    auto *layout = new QVBoxLayout(card);
    layout->setContentsMargins(20, 18, 20, 18);
    layout->setSpacing(10);

    auto *titleLabel = new QLabel(title, card);
    titleLabel->setStyleSheet("color: #AAB7CA; font-size: 14px; font-weight: 600;");

    *valueLabel = new QLabel("0", card);
    (*valueLabel)->setStyleSheet(QString("color: %1; font-size: 30px; font-weight: 700;").arg(accent));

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
    setStyleSheet("QWidget#dashboardPage { background-color: #151B27; color: #F4F7FB; }");

    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(32, 28, 32, 28);
    mainLayout->setSpacing(22);

    auto *heading = new QLabel("Dashboard", this);
    heading->setStyleSheet("font-size: 28px; font-weight: 700; color: #F4F7FB;");

    auto *subtitle = new QLabel("Your files, clearly organized.", this);
    subtitle->setStyleSheet("font-size: 14px; color: #9AA9BD;");

    auto *headerLayout = new QVBoxLayout;
    headerLayout->setSpacing(5);
    headerLayout->addWidget(heading);
    headerLayout->addWidget(subtitle);

    auto *scanButton = new QPushButton("  Scan Folder", this);
    scanButton->setCursor(Qt::PointingHandCursor);
    scanButton->setMinimumHeight(44);
    scanButton->setStyleSheet(
        "QPushButton { background-color: #3478F6; color: white; border: none; border-radius: 9px;"
        " padding: 0 20px; font-size: 14px; font-weight: 600; }"
        "QPushButton:hover { background-color: #2466DF; }"
        "QPushButton:pressed { background-color: #1D55BD; }"
        );
    connect(scanButton, &QPushButton::clicked, this, &Dashboard::scanFolderRequested);

    auto *topRow = new QHBoxLayout;
    topRow->addLayout(headerLayout);
    topRow->addStretch();
    topRow->addWidget(scanButton, 0, Qt::AlignVCenter);

    scanStatusValue = new QLabel("Ready to scan", this);
    scanStatusValue->setStyleSheet("color: #9AA9BD; font-size: 13px;");

    auto *sectionTitle = new QLabel("File overview", this);
    sectionTitle->setStyleSheet("font-size: 17px; font-weight: 600; color: #EAF0F8;");

    auto *cardsGrid = new QGridLayout;
    cardsGrid->setHorizontalSpacing(16);
    cardsGrid->setVerticalSpacing(16);
    cardsGrid->addWidget(createStatCard("Total files", "#FFFFFF", &totalFilesValue, this), 0, 0);
    cardsGrid->addWidget(createStatCard("Documents", "#62A5FF", &documentsValue, this), 0, 1);
    cardsGrid->addWidget(createStatCard("Images", "#A78BFA", &imagesValue, this), 1, 0);
    cardsGrid->addWidget(createStatCard("Videos", "#F6B85B", &videosValue, this), 1, 1);
    cardsGrid->addWidget(createStatCard("Duplicate files", "#F07878", &duplicatesValue, this), 2, 0, 1, 2);

    auto *tipCard = new QFrame(this);
    tipCard->setStyleSheet("background-color: #1B2B3D; border: 1px solid #2C4662; border-radius: 12px;");
    auto *tipLayout = new QVBoxLayout(tipCard);
    tipLayout->setContentsMargins(18, 15, 18, 15);
    auto *tipTitle = new QLabel("SafeSort tip", tipCard);
    tipTitle->setStyleSheet("font-size: 14px; font-weight: 700; color: #77B7FF; border: none;");
    auto *tipText = new QLabel("Review the selected files and destination before copying or moving anything. SafeSort should never overwrite your files silently.", tipCard);
    tipText->setWordWrap(true);
    tipText->setStyleSheet("font-size: 13px; color: #C1CDDC; border: none;");
    tipLayout->addWidget(tipTitle);
    tipLayout->addWidget(tipText);

    mainLayout->addLayout(topRow);
    mainLayout->addWidget(scanStatusValue);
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
