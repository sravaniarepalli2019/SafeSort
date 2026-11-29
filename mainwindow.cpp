#include "mainwindow.h"
#include "database.h"
#include "dashboard.h"
#include "scanner.h"

#include <QWidget>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QStackedWidget>
#include <QFileDialog>
#include <QMessageBox>
#include <QFrame>
#include <QDirIterator>
#include <QFileInfo>
#include <QSet>
#include <QTableWidget>
#include <QHeaderView>
#include <QTableWidgetItem>
#include <QFile>
#include <QCryptographicHash>
#include <QHash>
#include <QLocale>
#include <QLineEdit>
#include <QComboBox>
#include <QColor>
#include <QAbstractItemView>
#include <QApplication>
#include <QDir>
#include <QDateTime>
#include <QSharedPointer>
#include <QProgressDialog>
#include <QUuid>

// =====================================================
// FILE CATEGORIES
// =====================================================

enum FileCategory {
    Document,
    Image,
    Video,
    Other
};

FileCategory getFileCategory(const QString &extension)
{
    static const QSet<QString> documents = {
        "pdf", "doc", "docx", "txt", "rtf",
        "xls", "xlsx", "ppt", "pptx", "csv"
    };

    static const QSet<QString> images = {
        "jpg", "jpeg", "png", "gif", "bmp",
        "webp", "svg", "tiff", "ico"
    };

    static const QSet<QString> videos = {
        "mp4", "mkv", "avi", "mov", "wmv",
        "flv", "webm", "mpeg", "3gp"
    };

    if (documents.contains(extension))
        return Document;
    if (images.contains(extension))
        return Image;
    if (videos.contains(extension))
        return Video;

    return Other;
}

// =====================================================
// SHA-256 FILE HASH
// =====================================================

QString calculateFileHash(const QString &filePath)
{
    QFile file(filePath);

    if (!file.open(QIODevice::ReadOnly))
        return QString();

    QCryptographicHash hash(QCryptographicHash::Sha256);

    while (!file.atEnd()) {
        const QByteArray data = file.read(1024 * 1024);

        if (data.isEmpty() && file.error() != QFileDevice::NoError)
            return QString();

        hash.addData(data);
    }

    return QString::fromLatin1(hash.result().toHex());
}

// Stores enough information to safely undo the most recent transfer batch.
struct TransferRecord
{
    QString originalPath;
    QString destinationPath;
    bool wasMove = false;
    QString contentHash;
};

class NumericTableWidgetItem : public QTableWidgetItem
{
public:
    using QTableWidgetItem::QTableWidgetItem;
    bool operator<(const QTableWidgetItem &other) const override
    {
        return data(Qt::UserRole).toLongLong() < other.data(Qt::UserRole).toLongLong();
    }
};

// =====================================================
// MAIN WINDOW
// =====================================================

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle("SafeSort");
    resize(1280, 780);
    setMinimumSize(900, 600);

    QWidget *central = new QWidget(this);
    setCentralWidget(central);
    central->setStyleSheet(
        "QWidget { background-color: #151923; color: white; }"
        );

    QHBoxLayout *mainLayout = new QHBoxLayout(central);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    // =================================================
    // SIDEBAR
    // =================================================

    QWidget *sidebar = new QWidget;
    sidebar->setFixedWidth(220);
    sidebar->setStyleSheet("background-color: #1E2533;");

    QVBoxLayout *sideLayout = new QVBoxLayout(sidebar);
    sideLayout->setContentsMargins(15, 25, 15, 20);
    sideLayout->setSpacing(12);

    QLabel *logo = new QLabel("SafeSort");
    logo->setStyleSheet(
        "font-size: 28px; font-weight: bold;"
        "color: #4DA3FF; padding: 10px;"
        );


    const QString buttonStyle =
        "QPushButton {"
        " background-color: transparent;"
        " color: #B8C4D8;"
        " border: none;"
        " border-left: 4px solid transparent;"
        " padding: 13px 14px;"
        " text-align: left;"
        " border-radius: 7px;"
        " font-size: 15px;"
        " font-weight: 600;"
        "}"
        "QPushButton:hover {"
        " background-color: #29364B;"
        " color: white;"
        " border-left: 4px solid #4DA3FF;"
        "}";


    QPushButton *dashboardBtn = new QPushButton("Dashboard");
    QPushButton *organizeBtn = new QPushButton("Organize Files");
    QPushButton *historyBtn = new QPushButton("History");
    QPushButton *settingsBtn = new QPushButton("Settings");

    const QList<QPushButton*> buttons = {
        dashboardBtn, organizeBtn, historyBtn, settingsBtn
    };

    for (QPushButton *btn : buttons) {
        btn->setStyleSheet(buttonStyle);
        btn->setMinimumHeight(48);
        btn->setCursor(Qt::PointingHandCursor);
        sideLayout->addWidget(btn);
    }

    sideLayout->insertWidget(0, logo);
    sideLayout->addStretch();

    // =================================================
    // PAGE CONTAINER
    // =================================================

    QStackedWidget *pages = new QStackedWidget;

    // =================================================
    // DASHBOARD PAGE (separate Dashboard class)
    // =================================================

    Dashboard *dashboardPage = new Dashboard;

    // =================================================
    // ORGANIZE / PREVIEW PAGE
    // =================================================

    QWidget *organizePage = new QWidget;
    QVBoxLayout *organizeLayout = new QVBoxLayout(organizePage);
    organizeLayout->setContentsMargins(28, 24, 28, 24);
    organizeLayout->setSpacing(14);

    QLabel *organizeTitle = new QLabel("File Preview");
    organizeTitle->setStyleSheet(
        "font-size: 28px;"
        "font-weight: 700;"
        "color: #F4F7FB;"
        );

    QLabel *organizeInfo = new QLabel(
        "Review proposed file locations before organizing."
        );
    organizeInfo->setStyleSheet(
        "color: #91A2BC;"
        "font-size: 14px;"
        );

    QHBoxLayout *filterLayout = new QHBoxLayout;
    filterLayout->setSpacing(8);

    QLineEdit *searchBox = new QLineEdit;
    searchBox->setPlaceholderText("Search files by name...");
    searchBox->setMinimumHeight(38);
    searchBox->setStyleSheet(
        "QLineEdit {"
        " background-color: #202B40;"
        " color: #F4F7FB;"
        " padding: 10px 14px;"
        " border: 1px solid #34425B;"
        " border-radius: 9px;"
        " font-size: 14px;"
        "}"
        "QLineEdit:focus {"
        " border: 1px solid #4D91FF;"
        "}"
        );

    QComboBox *categoryFilter = new QComboBox;
    categoryFilter->addItems({
        "All Files", "Documents", "Images", "Videos",
        "Other Files", "Duplicates Only"
    });
    categoryFilter->setMinimumWidth(155);
    categoryFilter->setMinimumHeight(38);
    categoryFilter->setStyleSheet(
        "QComboBox {"
        " background-color: #202B40;"
        " color: white;"
        " padding: 9px;"
        " border: 1px solid #34425B;"
        " border-radius: 9px;"
        " font-size: 13px;"
        "}"
        "QComboBox:hover {"
        " border: 1px solid #4D91FF;"
        "}"
        "QComboBox QAbstractItemView {"
        " background-color: #202B40;"
        " color: white;"
        " selection-background-color: #3478F6;"
        "}"
        );

    QPushButton *refreshFilesBtn = new QPushButton("Refresh Files");
    refreshFilesBtn->setMinimumHeight(38);
    refreshFilesBtn->setEnabled(false);
    refreshFilesBtn->setToolTip("Rescan the previously selected source folder");
    refreshFilesBtn->setStyleSheet(
        "QPushButton { background-color: #159D75; color: white;"
        "font-weight: bold; border: none; border-radius: 6px; padding: 8px 14px; }"
        "QPushButton:hover { background-color: #18B889; }"
        "QPushButton:disabled { background-color: #465064; color: #AAB5C8; }"
        );

    filterLayout->addWidget(searchBox, 1);
    filterLayout->addWidget(categoryFilter);
    filterLayout->addWidget(refreshFilesBtn);


    QHBoxLayout *advancedFilterLayout = new QHBoxLayout;
    advancedFilterLayout->setSpacing(8);
    auto styleFilterCombo = [](QComboBox *combo) {
        combo->setMinimumHeight(34);
        combo->setStyleSheet(
            "QComboBox { background-color: #252E40; color: white;"
            "padding: 6px; border: 1px solid #39445A; border-radius: 6px; }"
            "QComboBox QAbstractItemView { background-color: #252E40;"
            "color: white; selection-background-color: #2878E8; }");
    };

    QComboBox *extensionFilter = new QComboBox;
    extensionFilter->addItem("All Extensions", "");
    const QList<QPair<QString, QString>> extensions = {
        {"PDF", "pdf"}, {"DOCX", "docx"}, {"DOC", "doc"}, {"TXT", "txt"},
        {"XLSX", "xlsx"}, {"CSV", "csv"}, {"PPTX", "pptx"},
        {"JPG", "jpg"}, {"JPEG", "jpeg"}, {"PNG", "png"}, {"GIF", "gif"},
        {"MP4", "mp4"}, {"MKV", "mkv"}, {"MOV", "mov"}, {"ZIP", "zip"}
    };
    for (const auto &entry : extensions)
        extensionFilter->addItem(entry.first, entry.second);
    extensionFilter->setToolTip("Filter by file extension");
    styleFilterCombo(extensionFilter);

    QComboBox *sizeFilter = new QComboBox;
    sizeFilter->addItem("All Sizes", "all");
    sizeFilter->addItem("Under 1 MB", "small");
    sizeFilter->addItem("1–100 MB", "medium");
    sizeFilter->addItem("Over 100 MB", "large");
    sizeFilter->setToolTip("Filter by file size");
    styleFilterCombo(sizeFilter);

    QComboBox *dateFilter = new QComboBox;
    dateFilter->addItem("Any Time", "all");
    dateFilter->addItem("Last 24 Hours", "day");
    dateFilter->addItem("Last 7 Days", "week");
    dateFilter->addItem("Last 30 Days", "month");
    dateFilter->setToolTip("Filter by last modified date");
    styleFilterCombo(dateFilter);

    QComboBox *sortFilter = new QComboBox;
    sortFilter->addItem("Original Order", "original");
    sortFilter->addItem("Name A–Z", "name_asc");
    sortFilter->addItem("Name Z–A", "name_desc");
    sortFilter->addItem("Smallest First", "size_asc");
    sortFilter->addItem("Largest First", "size_desc");
    sortFilter->addItem("Newest First", "date_desc");
    sortFilter->addItem("Oldest First", "date_asc");
    sortFilter->setToolTip("Sort files");
    styleFilterCombo(sortFilter);

    advancedFilterLayout->addWidget(extensionFilter, 1);
    advancedFilterLayout->addWidget(sizeFilter, 1);
    advancedFilterLayout->addWidget(dateFilter, 1);
    advancedFilterLayout->addWidget(sortFilter, 1);

    // Select destination and choose which files to transfer.
    QHBoxLayout *organizeActionLayout = new QHBoxLayout;

    QLineEdit *destinationBox = new QLineEdit;
    destinationBox->setPlaceholderText("Choose destination folder...");
    destinationBox->setMinimumHeight(38);
    destinationBox->setReadOnly(true);
    destinationBox->setStyleSheet(
        "QLineEdit { background-color: #252E40; color: white;"
        "padding: 8px; border: 1px solid #39445A; border-radius: 6px; }"
        );

    QPushButton *browseDestinationBtn = new QPushButton("Choose Destination");
    QPushButton *copyFilesBtn = new QPushButton("Copy Selected");
    QPushButton *moveFilesBtn = new QPushButton("Move Selected");
    copyFilesBtn->setEnabled(false);
    moveFilesBtn->setEnabled(false);


    const QString actionButtonStyle =
        "QPushButton {"
        " background-color: #3478F6;"
        " color: white;"
        " font-size: 13px;"
        " font-weight: 700;"
        " border: none;"
        " border-radius: 9px;"
        " padding: 11px 16px;"
        "}"
        "QPushButton:hover {"
        " background-color: #4A8CFF;"
        "}"
        "QPushButton:pressed {"
        " background-color: #245FCB;"
        "}"
        "QPushButton:disabled {"
        " background-color: #354258;"
        " color: #8795AA;"
        "}";

    browseDestinationBtn->setStyleSheet(actionButtonStyle);
    copyFilesBtn->setStyleSheet(actionButtonStyle);

    moveFilesBtn->setStyleSheet(
        "QPushButton {"
        " background-color: #159D75;"
        " color: white;"
        " font-size: 13px;"
        " font-weight: 700;"
        " border: none;"
        " border-radius: 9px;"
        " padding: 11px 16px;"
        "}"
        "QPushButton:hover {"
        " background-color: #18B889;"
        "}"
        "QPushButton:pressed {"
        " background-color: #117A5C;"
        "}"
        "QPushButton:disabled {"
        " background-color: #354258;"
        " color: #8795AA;"
        "}"
        );
    browseDestinationBtn->setMinimumHeight(42);
    copyFilesBtn->setMinimumHeight(42);
    moveFilesBtn->setMinimumHeight(42);

    organizeActionLayout->addWidget(destinationBox, 1);
    organizeActionLayout->addWidget(browseDestinationBtn);
    organizeActionLayout->addWidget(copyFilesBtn);
    organizeActionLayout->addWidget(moveFilesBtn);

    // =================================================
    // PREVIEW TABLE - SELECTION + SIX DATA COLUMNS
    // =================================================

    QTableWidget *previewTable = new QTableWidget;
    previewTable->setColumnCount(9);
    previewTable->setHorizontalHeaderLabels({
        "Select", "File Name", "Size", "Current Location",
        "Proposed Folder", "Duplicate Group", "Duplicate Status",
        "Modified Timestamp", "Original Row"
    });
    previewTable->setColumnHidden(7, true);
    previewTable->setColumnHidden(8, true);

    QHeaderView *header = previewTable->horizontalHeader();

    // Flexible columns use the available width.
    header->setSectionResizeMode(0, QHeaderView::Fixed);
    header->setSectionResizeMode(1, QHeaderView::Stretch);
    header->setSectionResizeMode(2, QHeaderView::Fixed);
    header->setSectionResizeMode(3, QHeaderView::Stretch);
    header->setSectionResizeMode(4, QHeaderView::Fixed);
    header->setSectionResizeMode(5, QHeaderView::Fixed);
    header->setSectionResizeMode(6, QHeaderView::Fixed);

    previewTable->setColumnWidth(0, 62);
    previewTable->setColumnWidth(2, 82);
    previewTable->setColumnWidth(4, 125);
    previewTable->setColumnWidth(5, 112);
    previewTable->setColumnWidth(6, 145);

    previewTable->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    previewTable->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    previewTable->setAlternatingRowColors(true);
    previewTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    previewTable->setSelectionMode(QAbstractItemView::SingleSelection);
    previewTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    previewTable->setWordWrap(false);
    previewTable->setShowGrid(true);
    previewTable->verticalHeader()->setDefaultSectionSize(36);
    previewTable->verticalHeader()->setFixedWidth(38);


    previewTable->setStyleSheet(
        "QTableWidget {"
        " background-color: #1B2537;"
        " color: #E6EDF7;"
        " gridline-color: #303D52;"
        " border: 1px solid #303D52;"
        " border-radius: 10px;"
        " alternate-background-color: #202C40;"
        " selection-background-color: #315F9F;"
        " selection-color: white;"
        "}"
        "QTableWidget::item {"
        " padding: 7px;"
        " border-bottom: 1px solid #303D52;"
        "}"
        "QTableWidget::item:hover {"
        " background-color: #293A55;"
        "}"
        "QHeaderView::section {"
        " background-color: #263650;"
        " color: #8FC0FF;"
        " padding: 11px 7px;"
        " font-weight: 700;"
        " border: none;"
        " border-bottom: 2px solid #3478F6;"
        "}"
        "QTableCornerButton::section {"
        " background-color: #263650;"
        " border: none;"
        "}"
        );


    QLabel *previewStatus = new QLabel(
        "Scan a folder first to see the preview."
        );
    previewStatus->setStyleSheet("color: #AAB5C8; padding: 4px;");

    organizeLayout->addWidget(organizeTitle);
    organizeLayout->addWidget(organizeInfo);
    organizeLayout->addLayout(filterLayout);
    organizeLayout->addLayout(advancedFilterLayout);
    organizeLayout->addLayout(organizeActionLayout);
    organizeLayout->addWidget(previewTable, 1);
    organizeLayout->addWidget(previewStatus);

    // =================================================
    // HISTORY PAGE
    // =================================================

    QWidget *historyPage = new QWidget;
    QVBoxLayout *historyLayout = new QVBoxLayout(historyPage);
    historyLayout->setContentsMargins(28, 24, 28, 24);

    QLabel *historyTitle = new QLabel("Operation History");
    historyTitle->setStyleSheet(
        "font-size: 28px;"
        "font-weight: 700;"
        "color: #F4F7FB;"
        );

    QPushButton *undoLastBtn = new QPushButton("Undo Last Operation");
    undoLastBtn->setMinimumHeight(42);
    undoLastBtn->setEnabled(false);
    undoLastBtn->setStyleSheet(
        "QPushButton {"
        " background-color: #D69E36;"
        " color: #151923;"
        " font-size: 14px;"
        " font-weight: 700;"
        " border: none;"
        " border-radius: 9px;"
        " padding: 12px 18px;"
        "}"
        "QPushButton:hover {"
        " background-color: #EAB64F;"
        "}"
        "QPushButton:pressed {"
        " background-color: #B98220;"
        "}"
        "QPushButton:disabled {"
        " background-color: #354258;"
        " color: #8795AA;"
        "}"
        );

    QLabel *historyInfo = new QLabel(
        "Your previous file operations will appear here."
        );
    historyInfo->setStyleSheet(
        "background-color: #202B40;"
        "color: #D5DFEF;"
        "font-size: 13px;"
        "padding: 18px;"
        "border: 1px solid #34425B;"
        "border-radius: 10px;"
        );
    historyInfo->setWordWrap(true);
    historyInfo->setText("No file operations yet.");
    historyInfo->setAlignment(Qt::AlignLeft | Qt::AlignTop);
    historyInfo->setMinimumHeight(300);

    QString databaseError;
    const bool databaseReady = Database::initialize(&databaseError);

    auto refreshHistory = [historyInfo, undoLastBtn, databaseReady]() {
        if (!databaseReady) {
            historyInfo->setText("History database is unavailable.");
            undoLastBtn->setEnabled(false);
            return;
        }

        QString error;
        const QList<QVariantMap> records = Database::history(&error);
        if (!error.isEmpty()) {
            historyInfo->setText("Could not load history: " + error);
            undoLastBtn->setEnabled(false);
            return;
        }

        if (records.isEmpty()) {
            historyInfo->setText("No file operations yet.");
        } else {
            QStringList lines;
            for (const QVariantMap &record : records) {
                const QString state = record.value("undone").toInt()
                ? " | UNDONE" : "";
                lines.append(QString("[%1] %2 | %3 -> %4%5")
                                 .arg(record.value("timestamp").toString())
                                 .arg(record.value("action").toString().toUpper())
                                 .arg(record.value("source_path").toString())
                                 .arg(record.value("destination_path").toString())
                                 .arg(state));
            }
            historyInfo->setText(lines.join("\n"));
        }

        QString undoError;
        undoLastBtn->setEnabled(!Database::latestUndoBatch(&undoError).isEmpty());
    };

    if (!databaseReady) {
        historyInfo->setText("Database error: " + databaseError);
        QMessageBox::warning(this, "SafeSort Database",
                             "Permanent history could not be initialized.\n\n"
                                 + databaseError);
    } else {
        refreshHistory();
    }

    historyLayout->addWidget(historyTitle);
    historyLayout->addWidget(undoLastBtn, 0, Qt::AlignLeft);
    historyLayout->addWidget(historyInfo);
    historyLayout->addStretch();

    // =================================================
    // SETTINGS PAGE
    // =================================================

    QWidget *settingsPage = new QWidget;
    QVBoxLayout *settingsLayout = new QVBoxLayout(settingsPage);
    settingsLayout->setContentsMargins(28, 24, 28, 24);

    QLabel *settingsTitle = new QLabel("Settings");
    settingsTitle->setStyleSheet(
        "font-size: 28px;"
        "font-weight: 700;"
        "color: #F4F7FB;"
        );

    QLabel *settingsInfo = new QLabel(
        "SafeSort Settings\n\n"
        "Application: SafeSort\n"
        "Version: 1.0\n"
        "Interface: Modern Dark Theme\n"
        "File scanning: Background processing\n"
        "Duplicate detection: SHA-256"
        );
    settingsInfo->setStyleSheet(
        "background-color: #202B40;"
        "color: #C3D1E3;"
        "font-size: 14px;"
        "padding: 20px;"
        "border: 1px solid #34425B;"
        "border-radius: 10px;"
        );

    settingsLayout->addWidget(settingsTitle);
    settingsLayout->addWidget(settingsInfo);
    settingsLayout->addStretch();

    // =================================================
    // ADD PAGES
    // =================================================

    pages->addWidget(dashboardPage);
    pages->addWidget(organizePage);
    pages->addWidget(historyPage);
    pages->addWidget(settingsPage);

    // =================================================
    // NAVIGATION
    // =================================================

    connect(dashboardBtn, &QPushButton::clicked,
            pages, [pages]() { pages->setCurrentIndex(0); });

    connect(organizeBtn, &QPushButton::clicked,
            pages, [pages]() { pages->setCurrentIndex(1); });

    connect(historyBtn, &QPushButton::clicked,
            pages, [pages]() { pages->setCurrentIndex(2); });

    connect(settingsBtn, &QPushButton::clicked,
            pages, [pages]() { pages->setCurrentIndex(3); });

    // =================================================
    // SEARCH AND CATEGORY FILTERS
    // =================================================

    auto applyFilters = [previewTable, searchBox, categoryFilter,
                         extensionFilter, sizeFilter, dateFilter, sortFilter]() {
        const QString searchText = searchBox->text().trimmed();
        const QString selectedCategory = categoryFilter->currentText();
        const QString selectedExtension = extensionFilter->currentData().toString();
        const QString selectedSize = sizeFilter->currentData().toString();
        const QString selectedDate = dateFilter->currentData().toString();
        const QDateTime now = QDateTime::currentDateTime();

        for (int row = 0; row < previewTable->rowCount(); ++row) {
            QTableWidgetItem *nameItem = previewTable->item(row, 1);
            QTableWidgetItem *sizeItem = previewTable->item(row, 2);
            QTableWidgetItem *folderItem = previewTable->item(row, 4);
            QTableWidgetItem *statusItem = previewTable->item(row, 6);
            QTableWidgetItem *modifiedItem = previewTable->item(row, 7);

            if (!nameItem || !sizeItem || !folderItem || !statusItem || !modifiedItem) {
                previewTable->setRowHidden(row, true);
                continue;
            }

            const QString fileName = nameItem->text();
            const QString extension = QFileInfo(fileName).suffix().toLower();
            const qint64 bytes = sizeItem->data(Qt::UserRole).toLongLong();
            const qint64 modifiedMs = modifiedItem->data(Qt::UserRole).toLongLong();
            const QDateTime modified = QDateTime::fromMSecsSinceEpoch(modifiedMs);

            const bool matchesSearch = fileName.contains(searchText, Qt::CaseInsensitive);
            const QString proposedFolder = folderItem->text();
            const QString duplicateStatus = statusItem->text();
            bool matchesCategory = true;

            if (selectedCategory == "Duplicates Only") {
                matchesCategory = duplicateStatus == "Duplicate Copy" ||
                                  duplicateStatus == "Original Copy";
            } else if (selectedCategory != "All Files") {
                matchesCategory = proposedFolder == selectedCategory;
            }

            const bool matchesExtension =
                selectedExtension.isEmpty() || extension == selectedExtension;

            bool matchesSize = true;
            if (selectedSize == "small") matchesSize = bytes < 1024LL * 1024LL;
            else if (selectedSize == "medium")
                matchesSize = bytes >= 1024LL * 1024LL &&
                              bytes <= 100LL * 1024LL * 1024LL;
            else if (selectedSize == "large")
                matchesSize = bytes > 100LL * 1024LL * 1024LL;

            bool matchesDate = true;
            if (selectedDate == "day") matchesDate = modified >= now.addDays(-1);
            else if (selectedDate == "week") matchesDate = modified >= now.addDays(-7);
            else if (selectedDate == "month") matchesDate = modified >= now.addDays(-30);

            previewTable->setRowHidden(row, !(matchesSearch && matchesCategory &&
                                              matchesExtension && matchesSize && matchesDate));
        }

        previewTable->setSortingEnabled(true);
        const QString sortMode = sortFilter->currentData().toString();
        if (sortMode == "name_asc") previewTable->sortItems(1, Qt::AscendingOrder);
        else if (sortMode == "name_desc") previewTable->sortItems(1, Qt::DescendingOrder);
        else if (sortMode == "size_asc") previewTable->sortItems(2, Qt::AscendingOrder);
        else if (sortMode == "size_desc") previewTable->sortItems(2, Qt::DescendingOrder);
        else if (sortMode == "date_desc") previewTable->sortItems(7, Qt::DescendingOrder);
        else if (sortMode == "date_asc") previewTable->sortItems(7, Qt::AscendingOrder);
        else previewTable->sortItems(8, Qt::AscendingOrder);
    };

    connect(searchBox, &QLineEdit::textChanged,
            this, [applyFilters]() { applyFilters(); });
    connect(categoryFilter, &QComboBox::currentTextChanged,
            this, [applyFilters]() { applyFilters(); });
    connect(extensionFilter, &QComboBox::currentIndexChanged,
            this, [applyFilters](int) { applyFilters(); });
    connect(sizeFilter, &QComboBox::currentIndexChanged,
            this, [applyFilters](int) { applyFilters(); });
    connect(dateFilter, &QComboBox::currentIndexChanged,
            this, [applyFilters](int) { applyFilters(); });
    connect(sortFilter, &QComboBox::currentIndexChanged,
            this, [applyFilters](int) { applyFilters(); });

    // BACKGROUND FILE SCANNER
    // =====================================================

    auto scanFolder = [this, dashboardPage, previewTable, previewStatus,
                       searchBox, categoryFilter, extensionFilter, sizeFilter,
                       dateFilter, sortFilter, applyFilters,
                       refreshFilesBtn, copyFilesBtn, moveFilesBtn]
        (const QString &folder, bool showCompletionDialog) {
            if (folder.isEmpty()) return;
            if (!QDir(folder).exists()) {
                dashboardPage->setScanStatus("Source folder is no longer available.");
                previewStatus->setText("The selected source folder could not be found.");
                QMessageBox::warning(this, "Folder Not Found",
                                     "The selected source folder no longer exists.");
                return;
            }

            this->setProperty("scannedRootFolder", folder);
            refreshFilesBtn->setEnabled(false);
            copyFilesBtn->setEnabled(false);
            moveFilesBtn->setEnabled(false);
            dashboardPage->setScanStatus("Scanning in background...");
            previewStatus->setText("Scanning files. You can cancel at any time.");

            auto *progress = new QProgressDialog("Preparing scan...", "Cancel Scan", 0, 100, this);
            progress->setWindowTitle("SafeSort Scan");
            progress->setWindowModality(Qt::WindowModal);
            progress->setMinimumDuration(0);
            progress->setValue(0);

            auto *worker = new Scanner(folder, this);
            connect(progress, &QProgressDialog::canceled, worker, &Scanner::cancel);
            connect(worker, &Scanner::progressChanged, this,
                    [progress, dashboardPage](int percent, const QString &message) {
                        progress->setLabelText(message);
                        progress->setValue(percent);
                        dashboardPage->setScanStatus(message);
                    });
            connect(worker, &Scanner::scanCompleted, this,
                    [this, progress, worker, dashboardPage, previewTable, previewStatus,
                     searchBox, categoryFilter, extensionFilter, sizeFilter,
                     dateFilter, sortFilter, applyFilters, refreshFilesBtn,
                     copyFilesBtn, moveFilesBtn, showCompletionDialog](const QVariantMap &result) {
                        progress->close();
                        progress->deleteLater();
                        refreshFilesBtn->setEnabled(true);

                        if (result.value("cancelled").toBool()) {
                            dashboardPage->setScanStatus("Scan cancelled. Previous results were kept.");
                            previewStatus->setText("Scan cancelled. Your previous preview is unchanged.");
                            return;
                        }

                        const QVariantList files = result.value("files").toList();
                        previewTable->setSortingEnabled(false);
                        previewTable->setRowCount(0);
                        QLocale locale;
                        for (const QVariant &entry : files) {
                            const QVariantMap file = entry.toMap();
                            const int row = previewTable->rowCount();
                            previewTable->insertRow(row);

                            auto *selectItem = new QTableWidgetItem;
                            selectItem->setFlags(Qt::ItemIsEnabled | Qt::ItemIsUserCheckable);
                            selectItem->setCheckState(Qt::Unchecked);
                            previewTable->setItem(row, 0, selectItem);

                            auto *nameItem = new QTableWidgetItem(file.value("name").toString());
                            nameItem->setToolTip(file.value("name").toString());
                            previewTable->setItem(row, 1, nameItem);

                            const qint64 fileSize = file.value("size").toLongLong();
                            auto *sizeItem = new NumericTableWidgetItem(locale.formattedDataSize(fileSize));
                            sizeItem->setData(Qt::UserRole, fileSize);
                            sizeItem->setTextAlignment(Qt::AlignCenter);
                            previewTable->setItem(row, 2, sizeItem);

                            auto *locationItem = new QTableWidgetItem(file.value("folder").toString());
                            locationItem->setToolTip(file.value("path").toString());
                            previewTable->setItem(row, 3, locationItem);

                            auto *categoryItem = new QTableWidgetItem(file.value("category").toString());
                            categoryItem->setTextAlignment(Qt::AlignCenter);
                            previewTable->setItem(row, 4, categoryItem);

                            auto *groupItem = new QTableWidgetItem(file.value("duplicateGroup").toString());
                            groupItem->setTextAlignment(Qt::AlignCenter);
                            previewTable->setItem(row, 5, groupItem);

                            const QString status = file.value("duplicateStatus").toString();
                            auto *statusItem = new QTableWidgetItem(status);
                            if (status == "Duplicate Copy") statusItem->setForeground(QColor("#FF7070"));
                            else if (status == "Original Copy" || status == "Unique") statusItem->setForeground(QColor("#42D392"));
                            else if (status == "Could not check") statusItem->setForeground(QColor("#F0B44D"));
                            previewTable->setItem(row, 6, statusItem);

                            const qint64 modifiedMs =
                                QFileInfo(file.value("path").toString()).lastModified().toMSecsSinceEpoch();
                            auto *modifiedItem = new NumericTableWidgetItem(QString::number(modifiedMs));
                            modifiedItem->setData(Qt::UserRole, modifiedMs);
                            previewTable->setItem(row, 7, modifiedItem);

                            auto *originalItem = new NumericTableWidgetItem(QString::number(row));
                            originalItem->setData(Qt::UserRole, row);
                            previewTable->setItem(row, 8, originalItem);
                        }

                        searchBox->clear();
                        categoryFilter->setCurrentIndex(0);
                        extensionFilter->setCurrentIndex(0);
                        sizeFilter->setCurrentIndex(0);
                        dateFilter->setCurrentIndex(0);
                        sortFilter->setCurrentIndex(0);
                        applyFilters();
                        const int documents = result.value("documents").toInt();
                        const int images = result.value("images").toInt();
                        const int videos = result.value("videos").toInt();
                        const int other = result.value("other").toInt();
                        const int total = files.size();
                        const int duplicates = result.value("duplicates").toInt();
                        const int errors = result.value("hashErrors").toInt();
                        dashboardPage->setStatistics(total, documents, images, videos, duplicates);
                        dashboardPage->setScanStatus(QString("Scan completed! %1 files found.").arg(total));
                        previewStatus->setText(QString("%1 files ready | %2 files in duplicate groups | %3 hash errors")
                                                   .arg(total).arg(duplicates).arg(errors));
                        copyFilesBtn->setEnabled(false);
                        moveFilesBtn->setEnabled(false);

                        if (showCompletionDialog) {
                            QMessageBox::information(this, "Scan Completed",
                                                     QString("File scanning completed!\n\nDocuments: %1\nImages: %2\nVideos: %3\nOther Files: %4\n\nTotal Files: %5\nFiles in duplicate groups: %6\nHash Errors: %7")
                                                         .arg(documents).arg(images).arg(videos).arg(other)
                                                         .arg(total).arg(duplicates).arg(errors));
                        }
                    });
            connect(worker, &QThread::finished, worker, &QObject::deleteLater);
            worker->start();
        };

    connect(dashboardPage, &Dashboard::scanFolderRequested, this,
            [this, scanFolder]() {
                const QString folder = QFileDialog::getExistingDirectory(
                    this, "Select Folder to Scan",
                    this->property("scannedRootFolder").toString());
                if (!folder.isEmpty())
                    scanFolder(folder, true);
            });

    connect(refreshFilesBtn, &QPushButton::clicked, this,
            [this, scanFolder]() {
                const QString folder = this->property("scannedRootFolder").toString();
                if (folder.isEmpty()) {
                    QMessageBox::information(this, "Nothing to Refresh",
                                             "Please scan a folder first.");
                    return;
                }
                scanFolder(folder, false);
            });

    // DESTINATION PICKER AND SELECTED FILE COPY / MOVE
    // =================================================
    auto lastOperation = QSharedPointer<QList<TransferRecord>>::create();


    connect(browseDestinationBtn, &QPushButton::clicked, this,
            [this, destinationBox]() {
                const QString folder = QFileDialog::getExistingDirectory(
                    this, "Choose Destination Folder");
                if (!folder.isEmpty())
                    destinationBox->setText(QDir::toNativeSeparators(folder));
            });

    auto updateTransferButtons = [previewTable, destinationBox,
                                  copyFilesBtn, moveFilesBtn]() {
        bool anySelected = false;
        for (int row = 0; row < previewTable->rowCount(); ++row) {
            QTableWidgetItem *check = previewTable->item(row, 0);
            if (check && check->checkState() == Qt::Checked) {
                anySelected = true;
                break;
            }
        }
        const bool ready = anySelected && !destinationBox->text().trimmed().isEmpty();
        copyFilesBtn->setEnabled(ready);
        moveFilesBtn->setEnabled(ready);
    };

    connect(destinationBox, &QLineEdit::textChanged,
            this, [updateTransferButtons]() { updateTransferButtons(); });

    connect(previewTable, &QTableWidget::itemChanged,
            this, [updateTransferButtons](QTableWidgetItem *item) {
                if (item && item->column() == 0)
                    updateTransferButtons();
            });

    auto transferSelectedFiles =
        [this, previewTable, destinationBox, historyInfo, previewStatus,
         updateTransferButtons, lastOperation, undoLastBtn,
         refreshHistory](bool moveFiles) {

            const QString destinationRoot = destinationBox->text().trimmed();
            if (destinationRoot.isEmpty()) {
                QMessageBox::warning(this, "Choose Destination",
                                     "Please choose a destination folder first.");
                return;
            }

            QStringList selectedPaths;
            for (int row = 0; row < previewTable->rowCount(); ++row) {
                QTableWidgetItem *check = previewTable->item(row, 0);
                if (!check || check->checkState() != Qt::Checked)
                    continue;

                QTableWidgetItem *name = previewTable->item(row, 1);
                QTableWidgetItem *location = previewTable->item(row, 3);
                if (name && location)
                    selectedPaths.append(QDir(location->text()).filePath(name->text()));
            }

            if (selectedPaths.isEmpty()) {
                QMessageBox::information(this, "No Files Selected",
                                         "Tick the checkbox beside the files you want.");
                return;
            }

            const QString action = moveFiles ? "move" : "copy";
            const QMessageBox::StandardButton answer = QMessageBox::question(
                this,
                moveFiles ? "Confirm Move" : "Confirm Copy",
                QString("You selected %1 file(s).\n\n"
                        "Action: %2\nDestination:\n%3\n\n"
                        "Original files %4.\n"
                        "If a filename already exists, SafeSort will create a numbered "
                        "filename instead of overwriting it.\n\nContinue?")
                    .arg(selectedPaths.size())
                    .arg(moveFiles ? "Move" : "Copy")
                    .arg(destinationRoot)
                    .arg(moveFiles ? "will be removed only after a successful move"
                                   : "will stay in their original locations"),
                QMessageBox::Yes | QMessageBox::No,
                QMessageBox::No);

            if (answer != QMessageBox::Yes)
                return;

            if (!QDir().mkpath(destinationRoot)) {
                QMessageBox::critical(this, "Destination Error",
                                      "SafeSort could not create or access the destination folder.");
                return;
            }

            int successCount = 0;
            int failedCount = 0;
            QStringList historyLines;
            QStringList errorMessages;
            QStringList successMessages;
            lastOperation->clear();
            const QString batchId = QUuid::createUuid().toString(QUuid::WithoutBraces);

            QApplication::setOverrideCursor(Qt::WaitCursor);

            for (int row = previewTable->rowCount() - 1; row >= 0; --row) {
                QTableWidgetItem *check = previewTable->item(row, 0);
                if (!check || check->checkState() != Qt::Checked)
                    continue;

                QTableWidgetItem *nameItem = previewTable->item(row, 1);
                QTableWidgetItem *locationItem = previewTable->item(row, 3);
                if (!nameItem || !locationItem) {
                    ++failedCount;
                    continue;
                }

                const QString fileName = nameItem->text();
                const QString sourcePath =
                    QDir(locationItem->text()).filePath(fileName);
                const QFileInfo sourceInfo(sourcePath);

                if (!sourceInfo.exists() || !sourceInfo.isFile()) {
                    ++failedCount;
                    errorMessages.append(
                        QString("File not found: %1").arg(sourcePath));
                    continue;
                }

                // Keep category folders in the chosen destination.
                const QString categoryName =
                    previewTable->item(row, 4)
                        ? previewTable->item(row, 4)->text()
                        : "Other Files";
                const QString targetFolder =
                    QDir(destinationRoot).filePath(categoryName);

                if (!QDir().mkpath(targetFolder)) {
                    ++failedCount;
                    errorMessages.append(
                        QString("Cannot create destination folder: %1")
                            .arg(targetFolder));
                    continue;
                }

                QString destinationPath =
                    QDir(targetFolder).filePath(fileName);

                if (QFileInfo::exists(destinationPath)) {
                    const QString base = sourceInfo.completeBaseName();
                    const QString suffix = sourceInfo.completeSuffix();
                    int copyNumber = 1;
                    do {
                        QString newName = base + QString(" (%1)").arg(copyNumber++);
                        if (!suffix.isEmpty())
                            newName += "." + suffix;
                        destinationPath = QDir(targetFolder).filePath(newName);
                    } while (QFileInfo::exists(destinationPath));
                }

                bool success = false;
                if (moveFiles) {
                    success = QFile::rename(sourcePath, destinationPath);
                    if (!success && QFile::copy(sourcePath, destinationPath)) {
                        if (QFile::remove(sourcePath)) {
                            success = true;
                        } else {
                            QFile::remove(destinationPath);
                        }
                    }
                } else {
                    success = QFile::copy(sourcePath, destinationPath);
                }

                if (success) {
                    ++successCount;
                    successMessages.append(
                        QString("%1 -> %2").arg(fileName, destinationPath));
                    historyLines.append(
                        QString("%1: %2 -> %3")
                            .arg(moveFiles ? "Moved" : "Copied")
                            .arg(sourcePath, destinationPath));

                    TransferRecord record;
                    record.originalPath = sourcePath;
                    record.destinationPath = destinationPath;
                    record.wasMove = moveFiles;
                    record.contentHash = calculateFileHash(destinationPath);
                    lastOperation->append(record);

                    QString saveError;
                    if (!Database::addOperation(
                            batchId,
                            moveFiles ? "move" : "copy",
                            sourcePath,
                            destinationPath,
                            record.contentHash,
                            &saveError)) {
                        historyLines.append("DATABASE WARNING: " + saveError);
                    }

                    if (moveFiles)
                        previewTable->removeRow(row);
                    else
                        check->setCheckState(Qt::Unchecked);
                } else {
                    ++failedCount;
                    errorMessages.append(
                        QString("%1 failed: %2")
                            .arg(fileName)
                            .arg(sourcePath));
                }
            }

            QApplication::restoreOverrideCursor();

            if (!historyLines.isEmpty()) {
                QString oldHistory = historyInfo->text();
                if (oldHistory == "No file operations yet.")
                    oldHistory.clear();

                historyInfo->setText(
                    oldHistory + QString("\n\n[%1]\n%2")
                                     .arg(QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss"))
                                     .arg(historyLines.join("\n")));
            }

            previewStatus->setText(
                QString("%1 completed: %2 | Failed: %3 | Files remaining in preview: %4")
                    .arg(moveFiles ? "Move" : "Copy")
                    .arg(successCount)
                    .arg(failedCount)
                    .arg(previewTable->rowCount()));

            updateTransferButtons();
            undoLastBtn->setEnabled(!lastOperation->isEmpty());

            QString resultMessage =
                QString("%1: %2 file(s)\nFailed: %3\n\n"
                        "Open History to review successful operations.")
                    .arg(moveFiles ? "Moved" : "Copied")
                    .arg(successCount)
                    .arg(failedCount);

            if (!successMessages.isEmpty()) {
                resultMessage += "\n\nSuccessful Files:\n";
                resultMessage += successMessages.join("\n");
            }

            if (!errorMessages.isEmpty()) {
                resultMessage += "\n\nFailed Files / Error Details:\n";
                resultMessage += errorMessages.join("\n");
            }

            QMessageBox::information(
                this,
                "Transfer Completed",
                resultMessage);
        };

    connect(copyFilesBtn, &QPushButton::clicked, this,
            [transferSelectedFiles]() { transferSelectedFiles(false); });
    connect(moveFilesBtn, &QPushButton::clicked, this,
            [transferSelectedFiles]() { transferSelectedFiles(true); });

    // =================================================
    // PERSISTENT UNDO - LOADS THE LAST BATCH FROM SQLITE
    // =================================================

    connect(undoLastBtn, &QPushButton::clicked, this,
            [this, historyInfo, undoLastBtn, refreshHistory, scanFolder]() {

                QString databaseError;
                const QList<QVariantMap> batch =
                    Database::latestUndoBatch(&databaseError);

                if (!databaseError.isEmpty()) {
                    QMessageBox::critical(this, "History Database Error",
                                          databaseError);
                    return;
                }

                if (batch.isEmpty()) {
                    QMessageBox::information(this, "Nothing to Undo",
                                             "There is no completed operation available to undo.");
                    undoLastBtn->setEnabled(false);
                    return;
                }

                const QMessageBox::StandardButton answer = QMessageBox::question(
                    this,
                    "Undo Last Operation",
                    QString("SafeSort will try to reverse the latest batch of %1 file(s).\n\n"
                            "Files changed since the operation or files whose original "
                            "locations are occupied will be skipped.\n\nContinue?")
                        .arg(batch.size()),
                    QMessageBox::Yes | QMessageBox::No,
                    QMessageBox::No);

                if (answer != QMessageBox::Yes)
                    return;

                int restoredCount = 0;
                int removedCopyCount = 0;
                int skippedCount = 0;
                QList<qint64> undoneIds;

                QApplication::setOverrideCursor(Qt::WaitCursor);

                for (const QVariantMap &record : batch) {
                    const qint64 id = record.value("id").toLongLong();
                    const QString action = record.value("action").toString();
                    const QString sourcePath = record.value("source_path").toString();
                    const QString destinationPath = record.value("destination_path").toString();
                    const QString expectedHash = record.value("content_hash").toString();

                    if (!QFileInfo::exists(destinationPath)) {
                        ++skippedCount;
                        continue;
                    }

                    const QString currentHash = calculateFileHash(destinationPath);
                    if (expectedHash.isEmpty() || currentHash != expectedHash) {
                        ++skippedCount;
                        continue;
                    }

                    bool success = false;

                    if (action == "move") {
                        if (QFileInfo::exists(sourcePath)) {
                            ++skippedCount;
                            continue;
                        }

                        const QString sourceFolder =
                            QFileInfo(sourcePath).absolutePath();

                        if (!QDir().mkpath(sourceFolder)) {
                            ++skippedCount;
                            continue;
                        }

                        success = QFile::rename(destinationPath, sourcePath);
                        if (!success && QFile::copy(destinationPath, sourcePath)) {
                            if (QFile::remove(destinationPath))
                                success = true;
                            else
                                QFile::remove(sourcePath);
                        }

                        if (success)
                            ++restoredCount;
                    } else if (action == "copy") {
                        success = QFile::remove(destinationPath);
                        if (success)
                            ++removedCopyCount;
                    } else {
                        ++skippedCount;
                        continue;
                    }

                    if (success)
                        undoneIds.append(id);
                    else
                        ++skippedCount;
                }

                QApplication::restoreOverrideCursor();

                QString markError;
                if (!undoneIds.isEmpty() &&
                    !Database::markUndone(undoneIds, &markError)) {
                    QMessageBox::critical(
                        this, "Undo History Error",
                        "Files were reversed, but SafeSort could not update the database:\n"
                            + markError);
                }

                refreshHistory();

                // Re-scan the original source folder so restored files reappear
                // and Dashboard counts / duplicate groups are recalculated.
                const QString sourceRoot =
                    this->property("scannedRootFolder").toString();
                if (!sourceRoot.isEmpty() && QDir(sourceRoot).exists())
                    scanFolder(sourceRoot, false);

                QMessageBox::information(
                    this,
                    "Undo Completed",
                    QString("Restored moved files: %1\nRemoved copied files: %2\n"
                            "Skipped: %3\n\nSkipped files were left untouched.")
                        .arg(restoredCount)
                        .arg(removedCopyCount)
                        .arg(skippedCount));
            });

    // =================================================

    mainLayout->addWidget(sidebar);
    mainLayout->addWidget(pages, 1);
}
