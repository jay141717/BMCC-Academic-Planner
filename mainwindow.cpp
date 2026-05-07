#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QFont>
#include <QFrame>
#include <QLabel>
#include <QLayout>
#include <QMessageBox>
#include <QRandomGenerator>
#include <QSignalBlocker>
#include <QSqlError>
#include <QSqlQuery>
#include <QVBoxLayout>
#include <algorithm>
#include <cmath>
#include <utility>
#include <QRegularExpression>
#include <QTime>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent),
    ui(new Ui::MainWindow),
    m_requiredListWidget(nullptr),
    m_electiveListWidget(nullptr),
    m_extraListWidget(nullptr),
    m_cityCollegeCSCheckBox(nullptr),
    m_johnJayCSCheckBox(nullptr),
    m_johnJayDSCheckBox(nullptr)
{
    ui->setupUi(this);

    setupDatabase();
    setupDynamicUi();
    setupStaticControls();
    setupPlanArea();
    applyAppStyle();
    clearPlanView();
}

MainWindow::~MainWindow()
{
    if (m_db.isOpen()) {
        m_db.close();
    }
    delete ui;
}

void MainWindow::setupDatabase()
{
    if (QSqlDatabase::contains("academic_planner_connection")) {
        m_db = QSqlDatabase::database("academic_planner_connection");
    } else {
        m_db = QSqlDatabase::addDatabase("QSQLITE", "academic_planner_connection");
    }

    const QStringList candidatePaths = {
        QCoreApplication::applicationDirPath() + "/academic_planner.db",
        QCoreApplication::applicationDirPath() + "/database/academic_planner.db",
        QDir::currentPath() + "/academic_planner.db",
        QDir::currentPath() + "/database/academic_planner.db"
    };

    QString dbPath;
    for (const QString &candidatePath : candidatePaths) {
        if (QFileInfo::exists(candidatePath)) {
            dbPath = candidatePath;
            break;
        }
    }

    if (dbPath.isEmpty()) {
        dbPath = candidatePaths.first();
    }

    m_db.setDatabaseName(dbPath);

    if (!m_db.open()) {
        QMessageBox::critical(
            this,
            "Database Error",
            "Could not open database:\n" + m_db.lastError().text() + "\n\nPath used:\n" + dbPath
            );
    }
}

void MainWindow::setupDynamicUi()
{
    m_requiredListWidget = new QListWidget(this);
    m_requiredListWidget->setObjectName("requiredCoursesListWidget");
    m_requiredListWidget->setSelectionMode(QAbstractItemView::NoSelection);
    m_requiredListWidget->setWordWrap(true);
    m_requiredListWidget->setAlternatingRowColors(true);
    m_requiredListWidget->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_requiredListWidget->setMinimumHeight(85);

    m_electiveListWidget = new QListWidget(this);
    m_electiveListWidget->setObjectName("electiveCoursesListWidget");
    m_electiveListWidget->setSelectionMode(QAbstractItemView::NoSelection);
    m_electiveListWidget->setWordWrap(true);
    m_electiveListWidget->setAlternatingRowColors(true);
    m_electiveListWidget->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_electiveListWidget->setMinimumHeight(85);

    m_extraListWidget = new QListWidget(this);
    m_extraListWidget->setObjectName("extraCoursesListWidget");
    m_extraListWidget->setSelectionMode(QAbstractItemView::NoSelection);
    m_extraListWidget->setWordWrap(true);
    m_extraListWidget->setAlternatingRowColors(true);
    m_extraListWidget->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_extraListWidget->setMinimumHeight(75);

    ui->requiredCoursesListGroupBox->setMinimumHeight(145);
    ui->electiveCoursesListGroupBox->setMinimumHeight(145);
    ui->extraCoursesListGroupBox->setMinimumHeight(135);

    auto *requiredLayout = new QVBoxLayout(ui->requiredCoursesListGroupBox);
    requiredLayout->setContentsMargins(8, 22, 8, 8);
    requiredLayout->setSpacing(0);
    requiredLayout->addWidget(m_requiredListWidget);

    auto *electiveLayout = new QVBoxLayout(ui->electiveCoursesListGroupBox);
    electiveLayout->setContentsMargins(8, 22, 8, 8);
    electiveLayout->setSpacing(0);
    electiveLayout->addWidget(m_electiveListWidget);

    auto *extraLayout = new QVBoxLayout(ui->extraCoursesListGroupBox);
    extraLayout->setContentsMargins(8, 22, 8, 8);
    extraLayout->setSpacing(0);
    extraLayout->addWidget(m_extraListWidget);

    auto *transferLayout = new QVBoxLayout(ui->transferDestinationListGroupBox);
    transferLayout->setContentsMargins(8, 22, 8, 8);

    m_cityCollegeCSCheckBox = new QCheckBox("City College CS", this);
    m_johnJayCSCheckBox = new QCheckBox("John Jay CS", this);
    m_johnJayDSCheckBox = new QCheckBox("John Jay DS", this);
    m_cityCollegeCSCheckBox->setToolTip("Show courses that help with transfer to City College CS.");
    m_johnJayCSCheckBox->setToolTip("Show courses that help with transfer to John Jay CS.");
    m_johnJayDSCheckBox->setToolTip("Show courses that help with transfer to John Jay DS.");

    transferLayout->addWidget(m_cityCollegeCSCheckBox);
    transferLayout->addWidget(m_johnJayCSCheckBox);
    transferLayout->addWidget(m_johnJayDSCheckBox);
    transferLayout->addStretch();

    connect(m_requiredListWidget, &QListWidget::itemChanged, this, &MainWindow::onRequiredItemChanged);
    connect(m_electiveListWidget, &QListWidget::itemChanged, this, &MainWindow::onElectiveItemChanged);
    connect(m_extraListWidget, &QListWidget::itemChanged, this, &MainWindow::onExtraItemChanged);

    connect(m_cityCollegeCSCheckBox, &QCheckBox::stateChanged, this, &MainWindow::onTransferSelectionChanged);
    connect(m_johnJayCSCheckBox, &QCheckBox::stateChanged, this, &MainWindow::onTransferSelectionChanged);
    connect(m_johnJayDSCheckBox, &QCheckBox::stateChanged, this, &MainWindow::onTransferSelectionChanged);
}

void MainWindow::setupStaticControls()
{
    setWindowTitle("Academic Planner");
    ui->menubar->hide();
    ui->leftPanel->setMinimumWidth(310);
    ui->verticalLayout->setContentsMargins(16, 16, 16, 16);
    ui->verticalLayout->setSpacing(10);
    ui->horizontalLayout_2->setContentsMargins(0, 0, 0, 0);
    ui->horizontalLayout_2->setSpacing(0);
    ui->horizontalLayout->setContentsMargins(0, 0, 0, 0);
    ui->horizontalLayout->setSpacing(0);

    ui->requiredCoursesListGroupBox->setMinimumHeight(145);
    ui->transferDestinationListGroupBox->setMinimumHeight(145);
    ui->electiveCoursesListGroupBox->setMinimumHeight(145);
    ui->extraCoursesListGroupBox->setMinimumHeight(135);

    if (auto *leftPanelLayout = ui->leftPanel->layout()) {
        leftPanelLayout->setContentsMargins(0, 0, 0, 0);
        leftPanelLayout->setSpacing(8);
    }
    ui->label->setText("Planner Filters");

    ui->majorComboBox->clear();
    ui->majorComboBox->addItem("Select Major");
    ui->majorComboBox->addItem("Computer Science");
    ui->majorComboBox->addItem("Data Science");
    ui->majorComboBox->setCurrentIndex(0);
    ui->majorComboBox->setToolTip("Choose the BMCC major to plan.");

    ui->startSemesterComboBox->clear();
    ui->startSemesterComboBox->addItem("Start in Fall");
    ui->startSemesterComboBox->addItem("Start in Winter");
    ui->startSemesterComboBox->addItem("Start in Spring");
    ui->startSemesterComboBox->addItem("Start in Summer");
    ui->startSemesterComboBox->setCurrentIndex(0);
    ui->startSemesterComboBox->setToolTip("Choose the first semester in the generated plan.");

    ui->financialAidCheckBox->setText("Keep Fall/Spring at 12+ credits");
    ui->financialAidCheckBox->setChecked(false);
    ui->financialAidCheckBox->setToolTip("Limit the plan to Fall and Spring terms with at least 12 credits when possible.");

    ui->internationalStudentCheckBox->setChecked(false);
    ui->internationalStudentCheckBox->hide();

    ui->honorsCheckBox->setChecked(false);
    ui->honorsCheckBox->setText("Prefer Honors courses");
    ui->honorsCheckBox->setToolTip("Prefer honors sections for eligible major courses.");

    ui->resetButton->setText("Reset Planner");
    ui->resetButton->setToolTip("Clear selections and return the planner to its starting state.");
    ui->statusbar->showMessage("Ready. Select a major to begin.");

    connect(ui->majorComboBox, qOverload<int>(&QComboBox::currentIndexChanged), this, &MainWindow::onMajorChanged);
    connect(ui->startSemesterComboBox, qOverload<int>(&QComboBox::currentIndexChanged), this, &MainWindow::onAnyFilterChanged);
    connect(ui->financialAidCheckBox, &QCheckBox::stateChanged, this, &MainWindow::onAnyFilterChanged);
    connect(ui->honorsCheckBox, &QCheckBox::stateChanged, this, &MainWindow::onAnyFilterChanged);

    connect(ui->resetButton, &QPushButton::clicked, this, &MainWindow::onResetClicked);
}

void MainWindow::setupPlanArea()
{
    if (ui->rightPanel->layout() == nullptr) {
        auto *rightLayout = new QVBoxLayout(ui->rightPanel);
        rightLayout->setContentsMargins(0, 0, 0, 0);
        rightLayout->setSpacing(0);
        rightLayout->addWidget(ui->planScrollArea, 1);
    }

    ui->planScrollArea->setWidgetResizable(true);
    ui->planScrollArea->setFrameShape(QFrame::NoFrame);

    if (ui->planContainer->layout() == nullptr) {
        auto *layout = new QVBoxLayout(ui->planContainer);
        layout->setContentsMargins(20, 18, 20, 20);
        layout->setSpacing(10);
        layout->addStretch();
    }

    if (ui->navigationWidget->layout() == nullptr) {
        auto *headerLayout = new QVBoxLayout(ui->navigationWidget);
        headerLayout->setContentsMargins(20, 18, 20, 14);
        headerLayout->setSpacing(4);

        auto *title = new QLabel("Academic Planner", ui->navigationWidget);
        title->setObjectName("appTitleLabel");

        auto *subtitle = new QLabel("Major planning, transfer alignment, course load, and section details.", ui->navigationWidget);
        subtitle->setObjectName("appSubtitleLabel");
        subtitle->setWordWrap(true);

        headerLayout->addWidget(title);
        headerLayout->addWidget(subtitle);
    }
}

void MainWindow::applyAppStyle()
{
    setMinimumSize(980, 680);

    setStyleSheet(R"(
        QMainWindow {
            background: #eef4f8;
            color: #172033;
            font-family: "Segoe UI";
            font-size: 10.5pt;
        }

        QWidget#centralwidget {
            background: #eef4f8;
        }

        QWidget#leftPanel {
            background: #fbfcfe;
            border-right: 1px solid #cfdbe7;
        }

        QWidget#rightPanel {
            background: #eef4f8;
        }

        QWidget#navigationWidget {
            background: #102a43;
            border-bottom: 4px solid #f2b84b;
        }

        QLabel {
            color: #172033;
        }

        QLabel#label {
            color: #102a43;
            font-size: 16pt;
            font-weight: 700;
            padding: 4px 0 10px 0;
        }

        QLabel#appTitleLabel {
            color: #ffffff;
            font-size: 21pt;
            font-weight: 700;
        }

        QLabel#appSubtitleLabel {
            color: #d4e7f2;
            font-size: 10.5pt;
        }

        QStatusBar {
            background: #fbfcfe;
            color: #52667a;
            border-top: 1px solid #cfdbe7;
            padding-left: 8px;
        }

        QStatusBar::item {
            border: 0;
        }

        QComboBox,
        QPushButton {
            min-height: 36px;
            border-radius: 6px;
            padding: 6px 10px;
        }

        QComboBox {
            background: #ffffff;
            border: 1px solid #c7d4e2;
            color: #172033;
        }

        QComboBox::drop-down {
            border: 0;
            width: 28px;
        }

        QComboBox QAbstractItemView {
            background: #ffffff;
            color: #172033;
            border: 1px solid #c7d4e2;
            selection-background-color: #dff3f7;
            selection-color: #102a43;
            outline: 0;
        }

        QComboBox:hover,
        QComboBox:focus {
            border: 1px solid #1687a7;
        }

        QToolTip {
            color: #ffffff;
            background: #102a43;
            border: 1px solid #0b1f33;
            padding: 5px;
        }

        QPushButton {
            background: #1687a7;
            color: #ffffff;
            border: 1px solid #1687a7;
            font-weight: 600;
        }

        QPushButton:hover {
            background: #0f6f8c;
        }

        QPushButton:pressed {
            background: #0a536a;
        }

        QCheckBox {
            color: #223047;
            spacing: 8px;
            min-height: 24px;
        }

        QCheckBox::indicator {
            width: 16px;
            height: 16px;
            border-radius: 3px;
            border: 1px solid #8ea3b8;
            background: #ffffff;
        }

        QCheckBox::indicator:checked {
            background: #1687a7;
            border-color: #1687a7;
        }

        QCheckBox::indicator:hover {
            border-color: #1687a7;
        }

        QGroupBox {
            color: #102a43;
            background: #ffffff;
            border: 1px solid #cfdae7;
            border-radius: 8px;
            margin-top: 14px;
            padding: 14px 8px 8px 8px;
            font-weight: 700;
        }

        QGroupBox:hover {
            border: 1px solid #b8c8d8;
        }

        QGroupBox::title {
            subcontrol-origin: margin;
            left: 10px;
            padding: 0 4px;
            background: #fbfcfe;
            color: #102a43;
        }

        QListWidget {
            background: #ffffff;
            border: 1px solid #d7e1eb;
            border-radius: 6px;
            color: #172033;
            outline: 0;
            padding: 2px;
        }

        QListWidget::item {
            padding: 7px 8px;
            border-bottom: 1px solid #e9eff5;
        }

        QListWidget::item:alternate {
            background: #f8fbfd;
        }

        QListWidget::item:hover {
            background: #e8f5f8;
        }

        QListWidget::item:checked {
            background: #dff3f7;
        }

        QListWidget::item:selected {
            background: #dff3f7;
            color: #102a43;
        }

        QScrollBar:vertical {
            background: #e4ecf3;
            width: 12px;
            margin: 0;
        }

        QScrollBar::handle:vertical {
            background: #aabdd0;
            border-radius: 6px;
            min-height: 26px;
        }

        QScrollBar::handle:vertical:hover {
            background: #879db4;
        }

        QScrollBar::add-line:vertical,
        QScrollBar::sub-line:vertical {
            height: 0;
        }

        QScrollArea,
        QWidget#planContainer {
            background: #eef4f8;
        }

        QLabel[planRole="title"] {
            color: #102a43;
            font-size: 20pt;
            font-weight: 800;
            padding-bottom: 2px;
        }

        QLabel[planRole="subtitle"] {
            color: #5a7084;
            font-size: 10.5pt;
            padding-bottom: 8px;
        }

        QLabel[planRole="section"] {
            color: #102a43;
            font-size: 12.5pt;
            font-weight: 700;
            padding-top: 8px;
        }

        QLabel[planRole="semester"] {
            color: #ffffff;
            background: #102a43;
            border-left: 4px solid #f2b84b;
            border-radius: 6px;
            font-size: 12.5pt;
            font-weight: 700;
            padding: 8px 10px;
            margin-top: 8px;
        }

        QLabel[planRole="metric"] {
            color: #18384f;
            background: #fff7e6;
            border: 1px solid #f2d08a;
            border-radius: 6px;
            padding: 10px 12px;
            font-weight: 600;
        }

        QLabel[planRole="course"] {
            color: #223047;
            background: #ffffff;
            border: 1px solid #d6e1ea;
            border-left: 4px solid #1687a7;
            border-radius: 6px;
            padding: 10px 12px;
            line-height: 130%;
        }

        QLabel[planRole="course"]:hover {
            border: 1px solid #b9d9e2;
            border-left: 4px solid #0f6f8c;
            background: #fbfdff;
        }

        QLabel[planRole="empty"] {
            color: #5c6f82;
            background: #ffffff;
            border: 1px dashed #b8c8d8;
            border-radius: 8px;
            font-size: 12pt;
            padding: 20px;
        }
    )");
}

bool MainWindow::isMajorSelected() const
{
    return ui->majorComboBox->currentIndex() > 0;
}

QString MainWindow::currentBmccMajorShortName() const
{
    if (!isMajorSelected()) {
        return "";
    }

    const QString selectedMajor = ui->majorComboBox->currentText().trimmed();
    if (selectedMajor == "Computer Science") {
        return "CS";
    }
    if (selectedMajor == "Data Science") {
        return "DS";
    }

    return selectedMajor.toUpper();
}

QString MainWindow::currentBmccMajorFullName() const
{
    if (!isMajorSelected()) {
        return "";
    }
    return currentBmccMajorShortName() == "CS" ? "BMCC CS" : "BMCC DS";
}

void MainWindow::onMajorChanged()
{
    loadDataForCurrentMajor();
}

void MainWindow::onAnyFilterChanged()
{
    if (m_isLoading) {
        return;
    }
    regeneratePlans();
}

void MainWindow::onTransferSelectionChanged()
{
    if (m_isLoading) {
        return;
    }

    rebuildTransferDependentData();
    regeneratePlans();
}

void MainWindow::onRequiredItemChanged(QListWidgetItem *item)
{
    if (m_isLoading || item == nullptr) {
        return;
    }

    const QString itemCode = item->data(CodeRole).toString();

    if (item->checkState() == Qt::Checked) {
        m_removedRequiredCodes.insert(itemCode);
    } else {
        m_removedRequiredCodes.remove(itemCode);
    }

    regeneratePlans();
}

void MainWindow::onElectiveItemChanged(QListWidgetItem *item)
{
    if (m_isLoading || item == nullptr) {
        return;
    }

    const QString itemCode = item->data(CodeRole).toString();

    if (item->checkState() == Qt::Checked) {
        m_checkedElectiveCodes.insert(itemCode);
    } else {
        if (m_checkedElectiveCodes.size() <= minimumElectiveCount()) {
            QSignalBlocker blocker(m_electiveListWidget);
            item->setCheckState(Qt::Checked);
            return;
        }

        m_checkedElectiveCodes.remove(itemCode);
    }

    regeneratePlans();
}

void MainWindow::onExtraItemChanged(QListWidgetItem *item)
{
    if (m_isLoading || item == nullptr) {
        return;
    }

    const QString itemCode = item->data(CodeRole).toString();

    if (item->checkState() == Qt::Checked) {
        m_checkedExtraCodes.insert(itemCode);
    } else {
        m_checkedExtraCodes.remove(itemCode);
    }

    regeneratePlans();
}

void MainWindow::onResetClicked()
{
    m_isLoading = true;

    {
        QSignalBlocker b1(ui->majorComboBox);
        QSignalBlocker b2(ui->startSemesterComboBox);
        QSignalBlocker b3(ui->financialAidCheckBox);
        QSignalBlocker b4(ui->honorsCheckBox);
        QSignalBlocker b5(m_cityCollegeCSCheckBox);
        QSignalBlocker b6(m_johnJayCSCheckBox);
        QSignalBlocker b7(m_johnJayDSCheckBox);

        ui->majorComboBox->setCurrentIndex(0);
        ui->startSemesterComboBox->setCurrentIndex(0);
        ui->financialAidCheckBox->setChecked(false);
        ui->honorsCheckBox->setChecked(false);

        if (ui->internationalStudentCheckBox) {
            ui->internationalStudentCheckBox->setChecked(false);
        }

        m_cityCollegeCSCheckBox->setChecked(false);
        m_johnJayCSCheckBox->setChecked(false);
        m_johnJayDSCheckBox->setChecked(false);
    }

    resetPlannerState();

    m_isLoading = false;
    clearPlanView();
    ui->statusbar->showMessage("Planner reset.");
}

void MainWindow::resetPlannerState()
{
    m_requiredCodes.clear();
    m_electiveCodes.clear();
    m_checkedElectiveCodes.clear();
    m_checkedExtraCodes.clear();
    m_removedRequiredCodes.clear();
    m_transferTagsForElectives.clear();
    m_transferTagsForExtras.clear();
    m_extraBaseTextByCode.clear();

    m_generatedPlan = GeneratedPlan();
    m_hasGeneratedPlan = false;

    clearListWidget(m_requiredListWidget);
    clearListWidget(m_electiveListWidget);
    clearListWidget(m_extraListWidget);
}

void MainWindow::loadDataForCurrentMajor()
{
    if (!m_db.isOpen()) {
        ui->statusbar->showMessage("Database is not open. Check that academic_planner.db is available.");
        return;
    }

    m_isLoading = true;

    resetPlannerState();

    if (!isMajorSelected()) {
        m_isLoading = false;
        clearPlanView();
        ui->statusbar->showMessage("Ready. Select a major to begin.");
        return;
    }

    loadRequiredCourses(currentBmccMajorFullName());
    loadElectiveCourses(currentBmccMajorFullName());
    chooseRandomElectives();
    rebuildTransferDependentData();
    normalizeElectiveSelectionForPlan();

    m_isLoading = false;
    regeneratePlans();
    ui->statusbar->showMessage("Loaded " + currentBmccMajorFullName() + " requirements.");
}

void MainWindow::loadRequiredCourses(const QString &bmccMajor)
{
    QSqlQuery query(m_db);
    query.prepare(
        "SELECT course_code, course_name, credits "
        "FROM curricula "
        "WHERE college_major = :major AND requirement_type = 'Required' "
        "ORDER BY course_code"
        );
    query.bindValue(":major", bmccMajor);

    if (!query.exec()) {
        QMessageBox::warning(this, "Query Error", query.lastError().text());
        return;
    }

    while (query.next()) {
        const QString code = query.value(0).toString().trimmed();
        const QString name = query.value(1).toString().trimmed();
        const QString credits = query.value(2).toString().trimmed();

        m_requiredCodes.insert(code);
        addCourseItem(m_requiredListWidget, code, name, credits, false);
    }
}

void MainWindow::loadElectiveCourses(const QString &bmccMajor)
{
    QSqlQuery query(m_db);
    query.prepare(
        "SELECT course_code, course_name, credits "
        "FROM curricula "
        "WHERE college_major = :major AND requirement_type = 'Elective' "
        "ORDER BY course_code"
        );
    query.bindValue(":major", bmccMajor);

    if (!query.exec()) {
        QMessageBox::warning(this, "Query Error", query.lastError().text());
        return;
    }

    while (query.next()) {
        const QString code = query.value(0).toString().trimmed();
        const QString name = query.value(1).toString().trimmed();
        const QString credits = query.value(2).toString().trimmed();

        m_electiveCodes.insert(code);
        addCourseItem(m_electiveListWidget, code, name, credits, false);
    }
}

void MainWindow::rebuildTransferDependentData()
{
    m_transferTagsForElectives.clear();
    m_transferTagsForExtras.clear();
    m_extraBaseTextByCode.clear();
    m_checkedExtraCodes.clear();

    clearListWidget(m_extraListWidget);

    const QStringList selectedPrograms = selectedTransferPrograms();

    for (const QString &program : selectedPrograms) {
        const QString collegeTo = collegeToValueForProgram(program);
        if (collegeTo.isEmpty()) {
            continue;
        }

        QSet<QString> coveredByCurrentPlanTargets;

        for (const QString &requiredCode : std::as_const(m_requiredCodes)) {
            const QString targetEquivalent = getEquivalentCourseForProgram(requiredCode, program);
            if (!targetEquivalent.isEmpty()) {
                coveredByCurrentPlanTargets.insert(targetEquivalent);
            }
        }

        for (const QString &electiveCode : std::as_const(m_electiveCodes)) {
            const QString targetEquivalent = getEquivalentCourseForProgram(electiveCode, program);

            if (!targetEquivalent.isEmpty() && equivalentBelongsToProgram(targetEquivalent, program)) {
                m_transferTagsForElectives[electiveCode].insert(program);
                coveredByCurrentPlanTargets.insert(targetEquivalent);
            }
        }

        QSqlQuery transferQuery(m_db);
        transferQuery.prepare(
            "SELECT DISTINCT course_code, equivalent_course "
            "FROM transfers "
            "WHERE college_to = :collegeTo "
            "ORDER BY equivalent_course, course_code"
            );
        transferQuery.bindValue(":collegeTo", collegeTo);

        if (!transferQuery.exec()) {
            continue;
        }

        while (transferQuery.next()) {
            const QString bmccCourseCode = transferQuery.value(0).toString().trimmed();
            const QString targetCourseCode = transferQuery.value(1).toString().trimmed();

            if (bmccCourseCode.isEmpty() || targetCourseCode.isEmpty()) {
                continue;
            }

            QSqlQuery targetBelongsQuery(m_db);
            targetBelongsQuery.prepare(
                "SELECT 1 FROM curricula "
                "WHERE course_code = :targetCode AND college_major = :program "
                "LIMIT 1"
                );
            targetBelongsQuery.bindValue(":targetCode", targetCourseCode);
            targetBelongsQuery.bindValue(":program", program);

            if (!targetBelongsQuery.exec() || !targetBelongsQuery.next()) {
                continue;
            }

            const bool isBmccExtra = courseExistsInCurriculaCategory(bmccCourseCode, "BMCC EXTRA");
            const bool isBmccCS = courseExistsInCurriculaCategory(bmccCourseCode, "BMCC CS");
            const bool isBmccDS = courseExistsInCurriculaCategory(bmccCourseCode, "BMCC DS");

            if (!isBmccExtra && !isBmccCS && !isBmccDS) {
                continue;
            }

            if (m_requiredCodes.contains(bmccCourseCode)) {
                continue;
            }

            if (m_electiveCodes.contains(bmccCourseCode)) {
                m_transferTagsForElectives[bmccCourseCode].insert(program);
                continue;
            }

            if (coveredByCurrentPlanTargets.contains(targetCourseCode)) {
                continue;
            }

            QString name;
            QString credits;

            if (isBmccExtra) {
                name = getCurriculaCourseName(bmccCourseCode, {"BMCC EXTRA"});
                credits = getCurriculaCourseCredits(bmccCourseCode, {"BMCC EXTRA"});
            } else {
                name = getCurriculaCourseName(bmccCourseCode, {"BMCC CS", "BMCC DS"});
                credits = getCurriculaCourseCredits(bmccCourseCode, {"BMCC CS", "BMCC DS"});
            }

            m_transferTagsForExtras[bmccCourseCode].insert(program);

            if (!m_extraBaseTextByCode.contains(bmccCourseCode)) {
                m_extraBaseTextByCode[bmccCourseCode] = buildCourseText(bmccCourseCode, name, credits);
            }
        }
    }

    refreshElectiveTexts();
    refreshExtraList();
}

void MainWindow::clearListWidget(QListWidget *listWidget)
{
    if (!listWidget) {
        return;
    }
    QSignalBlocker blocker(listWidget);
    listWidget->clear();
}

void MainWindow::addCourseItem(QListWidget *listWidget,
                               const QString &code,
                               const QString &name,
                               const QString &credits,
                               bool checked)
{
    if (!listWidget) {
        return;
    }

    const QString baseText = buildCourseText(code, name, credits);

    auto *item = new QListWidgetItem(baseText, listWidget);
    item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
    item->setCheckState(checked ? Qt::Checked : Qt::Unchecked);
    item->setData(CodeRole, code);
    item->setData(BaseTextRole, baseText);
}

void MainWindow::chooseRandomElectives()
{
    if (!m_electiveListWidget) {
        return;
    }

    const int minCount = minimumElectiveCount();
    const int total = m_electiveListWidget->count();

    if (total == 0) {
        return;
    }

    QList<int> indices;
    for (int i = 0; i < total; ++i) {
        indices.append(i);
    }

    for (int i = indices.size() - 1; i > 0; --i) {
        const int j = QRandomGenerator::global()->bounded(i + 1);
        indices.swapItemsAt(i, j);
    }

    QSignalBlocker blocker(m_electiveListWidget);

    for (int i = 0; i < total; ++i) {
        m_electiveListWidget->item(i)->setCheckState(Qt::Unchecked);
    }

    m_checkedElectiveCodes.clear();

    for (int i = 0; i < minCount && i < indices.size(); ++i) {
        QListWidgetItem *item = m_electiveListWidget->item(indices[i]);
        item->setCheckState(Qt::Checked);
        m_checkedElectiveCodes.insert(item->data(CodeRole).toString());
    }

    ui->statusbar->showMessage("Picked starter electives for the selected major.");
}

int MainWindow::minimumElectiveCount() const
{
    return currentBmccMajorShortName() == "CS" ? 2 : 3;
}

QStringList MainWindow::selectedTransferPrograms() const
{
    QStringList programs;
    if (m_cityCollegeCSCheckBox->isChecked()) programs << "City College CS";
    if (m_johnJayCSCheckBox->isChecked()) programs << "John Jay CS";
    if (m_johnJayDSCheckBox->isChecked()) programs << "John Jay DS";
    return programs;
}

QString MainWindow::collegeToValueForProgram(const QString &program) const
{
    if (program == "City College CS") return "City College";
    if (program == "John Jay CS" || program == "John Jay DS") return "John Jay College";
    return "";
}

QString MainWindow::buildCourseText(const QString &code,
                                    const QString &name,
                                    const QString &credits) const
{
    QString text = code;
    if (!name.isEmpty()) text += " - " + name;
    if (!credits.isEmpty()) text += " (" + credits + " cr)";
    return text;
}

QString MainWindow::buildTaggedText(const QString &baseText, const QSet<QString> &tags) const
{
    if (tags.isEmpty()) {
        return baseText;
    }

    QStringList sortedTags = tags.values();
    std::sort(sortedTags.begin(), sortedTags.end());
    return baseText + " [" + sortedTags.join(", ") + "]";
}

bool MainWindow::courseExistsInCurriculaCategory(const QString &courseCode, const QString &collegeMajor) const
{
    QSqlQuery query(m_db);
    query.prepare(
        "SELECT 1 FROM curricula "
        "WHERE course_code = :code AND college_major = :major LIMIT 1"
        );
    query.bindValue(":code", courseCode);
    query.bindValue(":major", collegeMajor);

    if (!query.exec()) {
        return false;
    }
    return query.next();
}

QString MainWindow::getCurriculaCourseName(const QString &courseCode, const QStringList &collegeMajors) const
{
    for (const QString &major : collegeMajors) {
        QSqlQuery query(m_db);
        query.prepare(
            "SELECT course_name FROM curricula "
            "WHERE course_code = :code AND college_major = :major LIMIT 1"
            );
        query.bindValue(":code", courseCode);
        query.bindValue(":major", major);

        if (query.exec() && query.next()) {
            return query.value(0).toString().trimmed();
        }
    }
    return "";
}

QString MainWindow::getCurriculaCourseCredits(const QString &courseCode, const QStringList &collegeMajors) const
{
    for (const QString &major : collegeMajors) {
        QSqlQuery query(m_db);
        query.prepare(
            "SELECT credits FROM curricula "
            "WHERE course_code = :code AND college_major = :major LIMIT 1"
            );
        query.bindValue(":code", courseCode);
        query.bindValue(":major", major);

        if (query.exec() && query.next()) {
            return query.value(0).toString().trimmed();
        }
    }
    return "";
}

QStringList MainWindow::preferredBmccMajorsForCourseLookup() const
{
    QStringList majors;

    // Prefer the currently selected BMCC major first
    if (currentBmccMajorShortName() == "CS") {
        majors << "BMCC CS" << "BMCC EXTRA" << "BMCC DS";
    } else if (currentBmccMajorShortName() == "DS") {
        majors << "BMCC DS" << "BMCC EXTRA" << "BMCC CS";
    } else {
        majors << "BMCC CS" << "BMCC DS" << "BMCC EXTRA";
    }

    return majors;
}

bool MainWindow::loadBmccCourseNode(const QString &courseCode, CourseNode &node) const
{
    const QStringList majors = preferredBmccMajorsForCourseLookup();

    for (const QString &major : majors) {
        QSqlQuery query(m_db);
        query.prepare(
            "SELECT course_code, course_name, credits, requirement_type, college_major, prerequisites "
            "FROM curricula "
            "WHERE course_code = :code AND college_major = :major "
            "LIMIT 1"
            );
        query.bindValue(":code", courseCode);
        query.bindValue(":major", major);

        if (query.exec() && query.next()) {
            node.code = query.value(0).toString().trimmed();
            node.name = query.value(1).toString().trimmed();
            node.credits = query.value(2).toString().trimmed().toInt();
            node.requirementType = query.value(3).toString().trimmed();
            node.collegeMajor = query.value(4).toString().trimmed();
            node.rawPrerequisites = query.value(5).toString().trimmed();
            node.prerequisiteGroups = parsePrerequisites(node.code, node.rawPrerequisites);
            return true;
        }
    }

    return false;
}

QString MainWindow::getEquivalentCourseForProgram(const QString &bmccCourseCode, const QString &program) const
{
    const QString collegeTo = collegeToValueForProgram(program);
    if (collegeTo.isEmpty()) {
        return "";
    }

    QSqlQuery query(m_db);
    query.prepare(
        "SELECT equivalent_course FROM transfers "
        "WHERE course_code = :bmccCode AND college_to = :collegeTo LIMIT 1"
        );
    query.bindValue(":bmccCode", bmccCourseCode);
    query.bindValue(":collegeTo", collegeTo);

    if (!query.exec() || !query.next()) {
        return "";
    }

    return query.value(0).toString().trimmed();
}

void MainWindow::refreshElectiveTexts()
{
    if (!m_electiveListWidget) {
        return;
    }

    QSignalBlocker blocker(m_electiveListWidget);

    for (int i = 0; i < m_electiveListWidget->count(); ++i) {
        QListWidgetItem *item = m_electiveListWidget->item(i);
        const QString code = item->data(CodeRole).toString();
        const QString baseText = item->data(BaseTextRole).toString();
        item->setText(buildTaggedText(baseText, m_transferTagsForElectives.value(code)));
    }
}

void MainWindow::refreshExtraList()
{
    if (!m_extraListWidget) {
        return;
    }

    QSignalBlocker blocker(m_extraListWidget);
    m_extraListWidget->clear();

    QStringList codes = m_transferTagsForExtras.keys();
    std::sort(codes.begin(), codes.end());

    for (const QString &code : codes) {
        const QString baseText = m_extraBaseTextByCode.value(code, code);

        auto *item = new QListWidgetItem(
            buildTaggedText(baseText, m_transferTagsForExtras.value(code)),
            m_extraListWidget
            );

        item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
        item->setCheckState(Qt::Unchecked);
        item->setData(CodeRole, code);
        item->setData(BaseTextRole, baseText);
    }
}

QVector<QSet<QString>> MainWindow::parsePrerequisites(const QString &courseCode, const QString &raw) const
{
    QVector<QSet<QString>> groups;
    const QString text = raw.trimmed();

    if (text.isEmpty() || text.compare("None", Qt::CaseInsensitive) == 0) {
        return groups;
    }

    if (courseCode == "CSC 203") {
        groups.append(QSet<QString>{"CSC 101", "CSC 103"});
        groups.append(QSet<QString>{"MAT 206", "MAT 200"});
        return groups;
    }

    QString normalized = text;
    normalized.replace(";", ",");
    const QStringList parts = normalized.split(",", Qt::SkipEmptyParts);

    for (QString part : parts) {
        part = part.trimmed();
        if (!part.isEmpty()) {
            groups.append(QSet<QString>{part});
        }
    }

    return groups;
}

QMap<QString, MainWindow::CourseNode> MainWindow::buildCourseGraph()
{
    QMap<QString, CourseNode> graph;

    if (!isMajorSelected()) {
        return graph;
    }

    QSet<QString> selectedCodes;

    for (const QString &code : std::as_const(m_requiredCodes)) {
        if (!m_removedRequiredCodes.contains(code)) {
            selectedCodes.insert(code);
        }
    }

    for (const QString &code : std::as_const(m_checkedElectiveCodes)) {
        selectedCodes.insert(code);
    }

    for (const QString &code : std::as_const(m_checkedExtraCodes)) {
        selectedCodes.insert(code);
    }

    for (const QString &code : std::as_const(selectedCodes)) {
        CourseNode node;
        if (!loadBmccCourseNode(code, node)) {
            continue;
        }
        graph[node.code] = node;
    }

    enforceHonors(graph);

    for (auto it = graph.begin(); it != graph.end(); ++it) {
        const QString courseCode = it.key();
        const QVector<QSet<QString>> prereqGroups = it->prerequisiteGroups;

        for (const QSet<QString> &group : prereqGroups) {
            for (const QString &pr : group) {
                if (graph.contains(pr)) {
                    graph[pr].outgoing.insert(courseCode);
                }
            }
        }
    }

    return graph;
}

QSet<QString> MainWindow::buildBaseSelectedCodesWithoutElectives() const
{
    QSet<QString> selectedCodes;

    for (const QString &code : m_requiredCodes) {
        if (!m_removedRequiredCodes.contains(code)) {
            selectedCodes.insert(code);
        }
    }

    for (const QString &code : m_checkedExtraCodes) {
        selectedCodes.insert(code);
    }

    return selectedCodes;
}

bool MainWindow::graphCanScheduleCourse(const QMap<QString, CourseNode> &graph,
                                        const QString &targetCourseCode) const
{
    if (!graph.contains(targetCourseCode)) {
        return false;
    }

    QSet<QString> remaining;
    for (auto it = graph.cbegin(); it != graph.cend(); ++it) {
        remaining.insert(it.key());
    }

    // Courses checked in Required are treated as already completed/transferred.
    QSet<QString> completed = m_removedRequiredCodes;

    QStringList termSequence = buildStartingTermSequence();

    for (int termIndex = 0; termIndex < termSequence.size() && !remaining.isEmpty(); ++termIndex) {
        const QString term = termSequence[termIndex];

        if (!termAllowedByFilters(term)) {
            continue;
        }

        int cap = creditCapForTerm(term);
        int usedCredits = 0;

        QVector<QString> available;
        for (const QString &code : remaining) {
            const CourseNode &node = graph[code];

            if (!prerequisitesSatisfied(node, completed)) {
                continue;
            }

            if (!courseAvailableInTerm(node.code, term)) {
                continue;
            }

            available.append(code);
        }

        if (available.isEmpty()) {
            continue;
        }

        QVector<QString> ordered = available;
        std::sort(ordered.begin(), ordered.end(), [&](const QString &a, const QString &b) {
            const CourseNode &na = graph[a];
            const CourseNode &nb = graph[b];

            if (a == targetCourseCode) return true;
            if (b == targetCourseCode) return false;

            return na.credits > nb.credits;
        });

        QVector<QString> takenThisTerm;

        for (const QString &code : ordered) {
            const CourseNode &node = graph[code];
            if (usedCredits + node.credits > cap) {
                continue;
            }

            takenThisTerm.append(code);
            usedCredits += node.credits;
        }

        for (const QString &code : takenThisTerm) {
            completed.insert(code);
            remaining.remove(code);
        }

        if (completed.contains(targetCourseCode)) {
            return true;
        }
    }

    return completed.contains(targetCourseCode);
}

bool MainWindow::electiveCanBeScheduled(const QString &electiveCode) const
{
    if (!isMajorSelected()) {
        return false;
    }

    CourseNode electiveNode;
    if (!loadBmccCourseNode(electiveCode, electiveNode)) {
        return false;
    }

    QSet<QString> selectedCodes = buildBaseSelectedCodesWithoutElectives();
    selectedCodes.insert(electiveCode);

    QMap<QString, CourseNode> graph;

    for (const QString &code : selectedCodes) {
        CourseNode node;
        if (!loadBmccCourseNode(code, node)) {
            continue;
        }
        graph[node.code] = node;
    }

    // Add prerequisite nodes recursively if they exist in BMCC data
    bool addedSomething = true;
    while (addedSomething) {
        addedSomething = false;

        QStringList currentKeys = graph.keys();
        for (const QString &code : currentKeys) {
            const CourseNode &node = graph[code];
            for (const QSet<QString> &group : node.prerequisiteGroups) {
                for (const QString &pr : group) {
                    if (!graph.contains(pr)) {
                        CourseNode prNode;
                        if (loadBmccCourseNode(pr, prNode)) {
                            graph[prNode.code] = prNode;
                            addedSomething = true;
                        }
                    }
                }
            }
        }
    }

    // If any prerequisite group has no satisfiable option inside the graph, fail immediately
    for (auto it = graph.begin(); it != graph.end(); ++it) {
        const CourseNode &node = it.value();
        for (const QSet<QString> &group : node.prerequisiteGroups) {
            bool groupPossible = false;
            for (const QString &option : group) {
                if (graph.contains(option)) {
                    groupPossible = true;
                    break;
                }
            }
            if (!groupPossible) {
                return false;
            }
        }
    }

    return graphCanScheduleCourse(graph, electiveCode);
}

void MainWindow::normalizeElectiveSelectionForPlan()
{
    if (!isMajorSelected() || !m_electiveListWidget) {
        return;
    }

    const int targetCount = minimumElectiveCount();

    QStringList allElectives;
    for (int i = 0; i < m_electiveListWidget->count(); ++i) {
        QListWidgetItem *item = m_electiveListWidget->item(i);
        allElectives.append(item->data(CodeRole).toString());
    }

    QSet<QString> feasibleSelected;
    QStringList selectedOrder;

    for (int i = 0; i < m_electiveListWidget->count(); ++i) {
        QListWidgetItem *item = m_electiveListWidget->item(i);
        const QString code = item->data(CodeRole).toString();

        if (m_checkedElectiveCodes.contains(code)) {
            selectedOrder.append(code);
        }
    }

    // Keep already selected electives only if they are actually schedulable
    for (const QString &code : selectedOrder) {
        if (electiveCanBeScheduled(code)) {
            feasibleSelected.insert(code);
        }
    }

    // Add replacements until we reach the required count
    for (const QString &code : allElectives) {
        if (feasibleSelected.size() >= targetCount) {
            break;
        }

        if (feasibleSelected.contains(code)) {
            continue;
        }

        if (electiveCanBeScheduled(code)) {
            feasibleSelected.insert(code);
        }
    }

    // Update checkboxes visually
    {
        QSignalBlocker blocker(m_electiveListWidget);
        m_checkedElectiveCodes = feasibleSelected;

        for (int i = 0; i < m_electiveListWidget->count(); ++i) {
            QListWidgetItem *item = m_electiveListWidget->item(i);
            const QString code = item->data(CodeRole).toString();
            item->setCheckState(m_checkedElectiveCodes.contains(code) ? Qt::Checked : Qt::Unchecked);
        }
    }
}

bool MainWindow::prerequisitesSatisfied(const CourseNode &course, const QSet<QString> &completed) const
{
    for (const QSet<QString> &group : course.prerequisiteGroups) {
        bool oneSatisfied = false;
        for (const QString &option : group) {
            if (completed.contains(option)) {
                oneSatisfied = true;
                break;
            }
        }
        if (!oneSatisfied) {
            return false;
        }
    }
    return true;
}

QStringList MainWindow::buildStartingTermSequence() const
{
    QStringList cycle = {"Fall","Winter","Spring","Summer"};

    QString start = "Fall";
    QString text = ui->startSemesterComboBox->currentText();

    if (text.contains("Winter")) start = "Winter";
    else if (text.contains("Spring")) start = "Spring";
    else if (text.contains("Summer")) start = "Summer";

    int idx = cycle.indexOf(start);

    QStringList result;
    for (int i = 0; i < 30; i++)
        result << cycle[(idx + i) % 4];

    return result;
}

QString MainWindow::nextTerm(const QString &term) const
{
    if (term == "Fall") return "Winter";
    if (term == "Winter") return "Spring";
    if (term == "Spring") return "Summer";
    return "Fall";
}

int MainWindow::creditCapForTerm(const QString &term) const
{
    if (term == "Winter") return 4;
    if (term == "Summer") return 16;
    return 18;
}

bool MainWindow::termAllowedByFilters(const QString &term) const
{
    if (ui->financialAidCheckBox->isChecked()) {
        return term == "Fall" || term == "Spring";
    }

    return true;
}

QString MainWindow::detectTermFromMeetingDates(const QString &meetingDates) const
{
    if (meetingDates.contains("01/02/2026") && meetingDates.contains("01/23/2026")) return "Winter";
    if (meetingDates.contains("01/26/2026") && meetingDates.contains("05/26/2026")) return "Spring";
    if (meetingDates.contains("02/02/2026") && meetingDates.contains("03/21/2026")) return "Spring";
    if (meetingDates.contains("03/24/2026") && meetingDates.contains("05/26/2026")) return "Spring";
    if (meetingDates.contains("05/28/2026") && meetingDates.contains("07/08/2026")) return "Summer";
    if (meetingDates.contains("07/20/2026") && meetingDates.contains("08/19/2026")) return "Summer";
    if (meetingDates.contains("08/28/2026") && meetingDates.contains("12/21/2026")) return "Fall";
    return "";
}

bool MainWindow::isStemCourse(const QString &courseCode) const
{
    return courseCode.startsWith("CIS") || courseCode.startsWith("CSC") || courseCode.startsWith("MAT");
}

bool MainWindow::sectionIsInPerson(const QString &instructionMode) const
{
    const QString m = instructionMode.toLower();
    return !(m.contains("online") || m.contains("asynchronous") || m.contains("virtual") || m.contains("distance"));
}

bool MainWindow::courseAvailableInTerm(const QString &courseCode, const QString &term) const
{
    if (isStemCourse(courseCode)) {
        QSqlQuery query(m_db);
        query.prepare(
            "SELECT meeting_dates FROM sections "
            "WHERE course_code = :code OR course_code = :codeH"
            );
        query.bindValue(":code", courseCode);
        query.bindValue(":codeH", courseCode + "H");

        if (!query.exec()) {
            return false;
        }

        while (query.next()) {
            const QString detected = detectTermFromMeetingDates(query.value(0).toString().trimmed());
            if (detected == term) {
                return true;
            }
        }
        return false;
    }

    if (courseCode == "PHY 215" || courseCode == "ENG 101") {
        return term == "Spring" || term == "Summer" || term == "Fall";
    }

    return true;
}

QVector<MainWindow::SectionInfo> MainWindow::getSectionsForCourseAndTerm(const QString &courseCode, const QString &term)
{
    QVector<SectionInfo> result;

    QSqlQuery query(m_db);
    query.prepare(
        "SELECT course_code, course_name, class_number, section, days_times, room, instructor, instruction_mode, meeting_dates "
        "FROM sections "
        "WHERE course_code = :code OR course_code = :codeH"
        );
    query.bindValue(":code", courseCode);
    query.bindValue(":codeH", courseCode + "H");

    if (!query.exec()) {
        return result;
    }

    while (query.next()) {
        SectionInfo info;
        info.courseCode = query.value(0).toString().trimmed();
        info.classNumber = query.value(2).toString().trimmed();
        info.section = query.value(3).toString().trimmed();
        info.daysTimes = query.value(4).toString().trimmed();
        info.room = query.value(5).toString().trimmed();
        info.instructor = query.value(6).toString().trimmed();
        info.instructionMode = query.value(7).toString().trimmed();
        info.meetingDates = query.value(8).toString().trimmed();
        info.term = detectTermFromMeetingDates(info.meetingDates);
        info.inPerson = sectionIsInPerson(info.instructionMode);
        info.writingIntensive = isWritingIntensiveSectionCode(info.section);

        if (info.term != term) {
            continue;
        }

        QSqlQuery profQuery(m_db);
        profQuery.prepare(
            "SELECT rating FROM professors WHERE instructor = :instructor LIMIT 1"
            );
        profQuery.bindValue(":instructor", info.instructor);

        if (profQuery.exec() && profQuery.next()) {
            info.rating = profQuery.value(0).toDouble();
            info.hasRating = true;
        }

        result.append(info);
    }

    return result;
}

int MainWindow::courseDifficulty(const QString &courseCode) const
{
    const QStringList parts = courseCode.split(' ', Qt::SkipEmptyParts);
    if (parts.size() < 2) {
        return 1;
    }

    bool ok = false;
    int number = parts[1].left(1).toInt(&ok);
    return ok ? std::max(1, number) : 1;
}

QVector<QString> MainWindow::orderAvailableCourses(const QVector<QString> &available,
                                                   const QMap<QString, CourseNode> &graph,
                                                   const QSet<QString> &remaining)
{

    QVector<QString> ordered = available;

    std::sort(ordered.begin(), ordered.end(), [&](const QString &a, const QString &b)
              {
                  const CourseNode &A = graph[a];
                  const CourseNode &B = graph[b];

                  // PRIORITY 1: required
                  if (A.requirementType != B.requirementType)
                      return A.requirementType == "Required";

                  // PRIORITY 2: unlock more courses
                  int unlockA = remainingDescendantsCount(a, graph, remaining);
                  int unlockB = remainingDescendantsCount(b, graph, remaining);
                  if (unlockA != unlockB) return unlockA > unlockB;

                  // PRIORITY 3: credits (pack more)
                  if (A.credits != B.credits) return A.credits > B.credits;

                  // PRIORITY 4: difficulty
                  return courseDifficulty(a) < courseDifficulty(b);
              });

    return ordered;
}

bool MainWindow::courseHasWritingIntensiveSection(const QString &courseCode)
{
    QSqlQuery query(m_db);
    query.prepare(
        "SELECT section FROM sections "
        "WHERE course_code = :code OR course_code = :codeH"
        );
    query.bindValue(":code", courseCode);
    query.bindValue(":codeH", courseCode + "H");

    if (!query.exec()) {
        return false;
    }

    while (query.next()) {
        if (isWritingIntensiveSectionCode(query.value(0).toString().trimmed())) {
            return true;
        }
    }

    return false;
}

bool MainWindow::isGeneralWritingBackup(const QString &courseCode, const QString &courseName) const
{
    if (courseCode.compare("SPE 100", Qt::CaseInsensitive) == 0 || courseCode.compare("SPE100", Qt::CaseInsensitive) == 0) {
        return true;
    }

    const QString name = courseName.toLower();
    return name.contains("individual and society")
           || name.contains("u.s. experience in its diversity")
           || name.contains("world cultures and global issues");
}

bool MainWindow::isHonorsCandidate(const QString &courseCode) const
{
    const QString major = currentBmccMajorShortName();

    if (major == "CS") {
        return courseCode == "CSC 211" || courseCode == "CSC 311" || courseCode == "CSC 350" || courseCode == "MAT 302";
    }

    if (major == "DS") {
        return courseCode == "MAT 301" || courseCode == "MAT 302" || courseCode == "CSC 211";
    }

    return false;
}

void MainWindow::enforceHonors(QMap<QString, CourseNode> &graph)
{
    if (!ui->honorsCheckBox->isChecked()) {
        return;
    }

    int honorsCount = 0;
    for (auto it = graph.begin(); it != graph.end(); ++it) {
        if (isHonorsCandidate(it.key())) {
            honorsCount++;
        }
    }

    if (honorsCount >= 2) {
        return;
    }

    QStringList candidates;
    if (currentBmccMajorShortName() == "CS") {
        candidates << "CSC 211" << "CSC 311" << "CSC 350" << "MAT 302";
    } else {
        candidates << "MAT 301" << "MAT 302" << "CSC 211";
    }

    for (const QString &code : candidates) {
        if (honorsCount >= 2) {
            break;
        }

        if (graph.contains(code)) {
            continue;
        }

        CourseNode node;
        if (!loadBmccCourseNode(code, node)) {
            continue;
        }

        graph[node.code] = node;
        honorsCount++;
    }
}

MainWindow::GeneratedPlan MainWindow::generatePlan()
{
    GeneratedPlan result;
    result.title = "Fastest";

    QMap<QString, CourseNode> graph = buildCourseGraph();
    if (graph.isEmpty()) {
        return result;
    }

    QSet<QString> remaining;
    for (auto it = graph.cbegin(); it != graph.cend(); ++it) {
        remaining.insert(it.key());
    }
    QSet<QString> completed = m_removedRequiredCodes;

    const QStringList termSequence = buildStartingTermSequence();

    for (int t = 0; t < termSequence.size() && !remaining.isEmpty(); ++t)
    {
        const QString term = termSequence[t];

        if (!termAllowedByFilters(term)) {
            continue;
        }

        SemesterPlan sem;
        sem.term = term;

        const int cap = creditCapForTerm(term);
        const bool regularTerm = (term == "Fall" || term == "Spring");
        const bool needsRegularMinimum =
            ui->financialAidCheckBox->isChecked() && regularTerm;

        auto sectionIsHonors = [&](const SectionInfo &section) -> bool {
            return isHonorsSectionCode(section.section) ||
                   section.courseCode.toUpper().endsWith('H');
        };

        QVector<QString> available;

        for (const QString &code : remaining)
        {
            const CourseNode &node = graph[code];

            if (!prerequisitesSatisfied(node, completed)) continue;
            if (!courseAvailableInTerm(node.code, term)) continue;

            available.append(code);
        }

        available = orderAvailableCourses(available, graph, remaining);

        if (ui->honorsCheckBox->isChecked()) {
            const int honorsSoFar =
                countMajorHonorsCourses(result.semesters) +
                countMajorHonorsCoursesInSemester(sem);

            if (honorsSoFar < 2) {
                std::stable_sort(available.begin(), available.end(),
                                 [&](const QString &a, const QString &b)
                                 {
                                     const bool aHonorsCandidate =
                                         isHonorsCandidate(a) && courseHasHonorsSectionInTerm(a, term);
                                     const bool bHonorsCandidate =
                                         isHonorsCandidate(b) && courseHasHonorsSectionInTerm(b, term);

                                     if (aHonorsCandidate != bHonorsCandidate) {
                                         return aHonorsCandidate;
                                     }

                                     return false;
                                 });
            }
        }

        for (const QString &code : available)
        {
            const CourseNode &node = graph[code];

            if (semesterAlreadyContainsCourse(sem, code)) continue;
            if (sem.totalCredits + node.credits > cap) continue;

            SectionInfo section;
            if (!chooseBestSectionForSemester(code, term, sem.courses, section)) {
                continue;
            }

            ScheduledCourse sc;
            sc.course = node;
            sc.section = section;
            sc.forced = m_checkedElectiveCodes.contains(code) || m_checkedExtraCodes.contains(code);
            sc.writingIntensive = section.writingIntensive;

            if (ui->honorsCheckBox->isChecked() && isHonorsCandidate(code))
            {
                const int currentHonorsCount =
                    countMajorHonorsCourses(result.semesters) +
                    countMajorHonorsCoursesInSemester(sem);

                const bool stillNeedMoreHonors = currentHonorsCount < 2;

                if (sectionIsHonors(section)) {
                    sc.honorsTagged = true;
                } else if (stillNeedMoreHonors && courseHasHonorsSectionInTerm(code, term)) {
                    continue;
                }
            }

            sem.courses.append(sc);
            sem.totalCredits += node.credits;
        }

        while (needsRegularMinimum && sem.totalCredits < 12)
        {
            bool added = false;

            for (const QString &code : available)
            {
                if (!remaining.contains(code)) continue;

                const CourseNode &node = graph[code];

                if (semesterAlreadyContainsCourse(sem, code)) continue;
                if (sem.totalCredits + node.credits > cap) continue;

                SectionInfo section;
                if (!chooseBestSectionForSemester(code, term, sem.courses, section)) {
                    continue;
                }

                ScheduledCourse sc;
                sc.course = node;
                sc.section = section;
                sc.forced = m_checkedElectiveCodes.contains(code) || m_checkedExtraCodes.contains(code);
                sc.writingIntensive = section.writingIntensive;

                if (ui->honorsCheckBox->isChecked() && isHonorsCandidate(code))
                {
                    const int currentHonorsCount =
                        countMajorHonorsCourses(result.semesters) +
                        countMajorHonorsCoursesInSemester(sem);

                    const bool stillNeedMoreHonors = currentHonorsCount < 2;

                    if (sectionIsHonors(section)) {
                        sc.honorsTagged = true;
                    } else if (stillNeedMoreHonors && courseHasHonorsSectionInTerm(code, term)) {
                        continue;
                    }
                }

                sem.courses.append(sc);
                sem.totalCredits += node.credits;

                added = true;
                break;
            }

            if (!added) {
                break;
            }
        }

        if (sem.courses.isEmpty()) {
            continue;
        }

        if (needsRegularMinimum && sem.totalCredits < 12) {
            QSet<QString> simulatedRemaining = remaining;
            QSet<QString> simulatedCompleted = completed;

            for (const ScheduledCourse &sc : sem.courses) {
                simulatedCompleted.insert(sc.course.code);
                simulatedRemaining.remove(sc.course.code);
            }

            const bool last = isLastSchedulableSemester(term, simulatedRemaining, graph, simulatedCompleted);

            if (!last) {
                continue;
            }
        }

        for (const ScheduledCourse &sc : sem.courses)
        {
            completed.insert(sc.course.code);
            remaining.remove(sc.course.code);
        }

        result.semesters.append(sem);
    }

    annotateWritingAndHonors(result.semesters);
    result.metrics = computeMetrics(result.semesters);

    return result;
}

void MainWindow::annotateWritingAndHonors(QVector<SemesterPlan> &semesters)
{
    ScheduledCourse *chosenWritingCourse = nullptr;
    ScheduledCourse *forcedWritingCourse = nullptr;

    for (SemesterPlan &sem : semesters) {
        for (ScheduledCourse &sc : sem.courses) {
            sc.writingIntensive = false;

            const bool chosenSectionIsWI = sc.section.writingIntensive;

            if (chosenSectionIsWI && forcedWritingCourse == nullptr && sc.forced) {
                forcedWritingCourse = &sc;
            }

            if (chosenSectionIsWI && chosenWritingCourse == nullptr) {
                chosenWritingCourse = &sc;
            }
        }
    }

    if (forcedWritingCourse != nullptr) {
        chosenWritingCourse = forcedWritingCourse;
    }

    if (chosenWritingCourse != nullptr) {
        chosenWritingCourse->writingIntensive = true;

        if (!chosenWritingCourse->note.contains("Writing Intensive")) {
            if (!chosenWritingCourse->note.isEmpty()) {
                chosenWritingCourse->note += " | ";
            }
            chosenWritingCourse->note += "Writing Intensive";
        }
    } else {
        for (SemesterPlan &sem : semesters) {
            for (ScheduledCourse &sc : sem.courses) {
                if (isGeneralWritingBackup(sc.course.code, sc.course.name)) {
                    if (!sc.note.contains("Must take one Writing Intensive of these")) {
                        if (!sc.note.isEmpty()) {
                            sc.note += " | ";
                        }
                        sc.note += "Must take one Writing Intensive of these";
                    }
                }
            }
        }
    }

    if (ui->honorsCheckBox->isChecked()) {
        for (SemesterPlan &sem : semesters) {
            for (ScheduledCourse &sc : sem.courses) {
                if (isGeneralWritingBackup(sc.course.code, sc.course.name)) {
                    if (!sc.note.contains("Must take two Honors from these")) {
                        if (!sc.note.isEmpty()) {
                            sc.note += " | ";
                        }
                        sc.note += "Must take two Honors from these";
                    }
                }
            }
        }
    }
}

MainWindow::PlanMetrics MainWindow::computeMetrics(const QVector<SemesterPlan> &semesters) const
{
    PlanMetrics m;
    if (semesters.isEmpty()) {
        return m;
    }

    const int semCount = semesters.size();
    m.timeframePct = std::max(50, 100 - (semCount - 2) * 10);

    QVector<int> difficultyTotals;
    double ratingSum = 0.0;
    int ratingCount = 0;
    int remoteCount = 0;
    int totalCourses = 0;

    for (const SemesterPlan &sem : semesters) {
        int diffTotal = 0;

        for (const ScheduledCourse &sc : sem.courses) {
            diffTotal += courseDifficulty(sc.course.code);
            if (sc.section.hasRating) {
                ratingSum += sc.section.rating;
                ratingCount++;
            }
            if (!sc.section.inPerson) {
                remoteCount++;
            }
            totalCourses++;
        }

        difficultyTotals.append(diffTotal);
    }

    double avgDiff = 0.0;
    for (int v : difficultyTotals) avgDiff += v;
    avgDiff /= difficultyTotals.size();

    double variance = 0.0;
    for (int v : difficultyTotals) variance += (v - avgDiff) * (v - avgDiff);
    variance /= difficultyTotals.size();

    m.balancePct = std::max(55, 100 - static_cast<int>(variance * 6.0));

    const double avgRating = ratingCount > 0 ? (ratingSum / ratingCount) : 3.0;
    m.ratingPct = std::min(100, std::max(50, static_cast<int>(avgRating * 20.0)));

    const double remoteRatio = totalCourses > 0 ? static_cast<double>(remoteCount) / totalCourses : 0.0;
    m.timePct = std::min(100, std::max(50, static_cast<int>(60 + remoteRatio * 40)));

    m.timeframePct = std::min(100, m.timeframePct + 8);

    return m;
}

QString MainWindow::buildMetricsSummary(const GeneratedPlan &plan) const
{
    return QString("Timeframe: %1%    Balance: %2%    Time/Modality: %3%    Professors: %4%")
    .arg(plan.metrics.timeframePct)
        .arg(plan.metrics.balancePct)
        .arg(plan.metrics.timePct)
        .arg(plan.metrics.ratingPct);
}

QString MainWindow::buildPlanSubtitle(const GeneratedPlan &plan) const
{
    int courseCount = 0;
    int creditCount = 0;

    for (const SemesterPlan &sem : plan.semesters) {
        courseCount += sem.courses.size();
        creditCount += sem.totalCredits;
    }

    return QString("%1 semesters planned | %2 courses | %3 credits")
        .arg(plan.semesters.size())
        .arg(courseCount)
        .arg(creditCount);
}

void MainWindow::regeneratePlans()
{
    if (!isMajorSelected()) {
        m_generatedPlan = GeneratedPlan();
        m_hasGeneratedPlan = false;
        clearPlanView();
        ui->statusbar->showMessage("Ready. Select a major to begin.");
        return;
    }

    normalizeElectiveSelectionForPlan();

    m_generatedPlan = generatePlan();
    m_hasGeneratedPlan = true;

    renderCurrentPlan();
    ui->statusbar->showMessage("Plan updated.");
}

void MainWindow::clearPlanView()
{
    QVBoxLayout *layout = qobject_cast<QVBoxLayout *>(ui->planContainer->layout());
    if (!layout) {
        return;
    }

    clearLayout(layout);
    layout->addWidget(createPlanLine("Select a major to generate your semester plan.", false, "empty"));
    layout->addStretch();
}

void MainWindow::renderCurrentPlan()
{
    QVBoxLayout *layout = qobject_cast<QVBoxLayout *>(ui->planContainer->layout());
    if (!layout) {
        return;
    }

    clearLayout(layout);

    if (!m_hasGeneratedPlan) {
        layout->addWidget(createPlanLine("Select a major to generate your semester plan.", false, "empty"));
        layout->addStretch();
        return;
    }

    const GeneratedPlan &plan = m_generatedPlan;

    layout->addWidget(createPlanLine("Current Plan", true, "title"));
    layout->addWidget(createPlanLine(buildPlanSubtitle(plan), false, "subtitle"));
    layout->addWidget(createPlanLine("Major: " + currentBmccMajorFullName() + "    Strategy: " + plan.title, false, "section"));
    layout->addWidget(createPlanLine(buildMetricsSummary(plan), false, "metric"));

    layout->addSpacing(10);

    if (plan.semesters.isEmpty()) {
        layout->addWidget(createPlanLine(
            "No schedulable plan was found with the current filters. Try allowing more terms or choosing different electives.",
            false,
            "empty"));
        layout->addStretch();
        return;
    }

    for (const SemesterPlan &sem : plan.semesters) {
        layout->addWidget(createPlanLine(
            sem.term + " (" + QString::number(sem.totalCredits) + " cr)", true, "semester"));

        for (const ScheduledCourse &sc : sem.courses) {
            const QString displayCode =
                (sc.honorsTagged && sc.section.courseCode.toUpper().endsWith('H'))
                    ? sc.section.courseCode
                    : sc.course.code;

            QString line = QString("%1 - %2 (%3 cr)\nProfessor: %4")
                               .arg(displayCode)
                               .arg(sc.course.name)
                               .arg(sc.course.credits)
                               .arg(sc.section.instructor);

            if (sc.section.hasRating) {
                line += QString(" | Rating: %1")
                .arg(QString::number(sc.section.rating, 'f', 1));
            } else {
                line += " | Rating: N/A";
            }

            line += QString("\nSchedule: %1\nMode: %2")
                        .arg(sc.section.daysTimes.isEmpty() ? "TBA" : sc.section.daysTimes)
                        .arg(sc.section.instructionMode.isEmpty() ? "TBA" : sc.section.instructionMode);

            if (!sc.note.isEmpty()) {
                line += "\nNote: " + sc.note;
            }

            layout->addWidget(createPlanLine(line, false, "course"));
        }

        layout->addSpacing(8);
    }

    layout->addStretch();
}

QWidget *MainWindow::createPlanLine(const QString &text, bool bold, const QString &role)
{
    auto *label = new QLabel(text, this);
    label->setWordWrap(true);
    label->setTextInteractionFlags(Qt::TextSelectableByMouse);
    label->setCursor(Qt::IBeamCursor);
    if (!role.isEmpty()) {
        label->setProperty("planRole", role);
    }

    QFont font = label->font();
    font.setBold(bold);
    if (bold) {
        font.setPointSize(font.pointSize() + 1);
    }
    label->setFont(font);
    return label;
}

void MainWindow::clearLayout(QLayout *layout)
{
    if (!layout) {
        return;
    }

    while (QLayoutItem *item = layout->takeAt(0)) {
        if (item->widget()) {
            item->widget()->deleteLater();
        }
        if (item->layout()) {
            clearLayout(item->layout());
            delete item->layout();
        }
        delete item;
    }
}

bool MainWindow::semesterAlreadyContainsCourse(const SemesterPlan &semester,
                                               const QString &courseCode) const
{
    for (const ScheduledCourse &sc : semester.courses) {
        if (sc.course.code == courseCode) {
            return true;
        }
    }
    return false;
}

bool MainWindow::isWritingIntensiveSectionCode(const QString &sectionText) const
{
    // Writing intensive means the SECTION CODE contains W right before the hyphen,
    // e.g. 050W-LEC Regular. It should NOT match "Six Wk 1".
    QRegularExpression re(R"((^|\s)[A-Za-z0-9]+W-)");
    return re.match(sectionText).hasMatch();
}

bool MainWindow::sectionConflicts(const SectionInfo &a, const SectionInfo &b) const
{
    auto expandDays = [](const QString &dayBlock) -> QStringList {
        QStringList days;
        QString s = dayBlock.trimmed();

        const QStringList valid = {"Mo", "Tu", "We", "Th", "Fr", "Sa", "Su"};

        int i = 0;
        while (i + 1 < s.size()) {
            QString token = s.mid(i, 2);
            if (valid.contains(token)) {
                days << token;
                i += 2;
            } else {
                ++i;
            }
        }

        return days;
    };

    auto parseLines = [&](const QString &daysTimes) {
        struct Meeting {
            QStringList days;
            QTime start;
            QTime end;
            bool valid = false;
        };

        QVector<Meeting> meetings;
        const QStringList lines = daysTimes.split('\n', Qt::SkipEmptyParts);

        QRegularExpression re(R"(^\s*([A-Za-z]+)\s+(\d{1,2}:\d{2}[AP]M)\s*-\s*(\d{1,2}:\d{2}[AP]M)\s*$)");

        for (const QString &line : lines) {
            auto match = re.match(line.trimmed());
            if (!match.hasMatch()) {
                continue;
            }

            Meeting m;
            m.days = expandDays(match.captured(1));
            m.start = QTime::fromString(match.captured(2), "h:mmAP");
            m.end   = QTime::fromString(match.captured(3), "h:mmAP");
            m.valid = m.start.isValid() && m.end.isValid() && !m.days.isEmpty();

            if (m.valid) {
                meetings.append(m);
            }
        }

        return meetings;
    };

    const auto meetingsA = parseLines(a.daysTimes);
    const auto meetingsB = parseLines(b.daysTimes);

    if (meetingsA.isEmpty() || meetingsB.isEmpty()) {
        return false;
    }

    for (const auto &ma : meetingsA) {
        for (const auto &mb : meetingsB) {
            bool sameDay = false;
            for (const QString &d : ma.days) {
                if (mb.days.contains(d)) {
                    sameDay = true;
                    break;
                }
            }

            if (!sameDay) {
                continue;
            }

            const bool overlap = (ma.start < mb.end) && (mb.start < ma.end);
            if (overlap) {
                return true;
            }
        }
    }

    return false;
}

bool MainWindow::chooseBestSectionForSemester(const QString &courseCode,
                                              const QString &term,
                                              const QVector<ScheduledCourse> &existingCourses,
                                              SectionInfo &outSection)
{
    QVector<SectionInfo> sections = getSectionsForCourseAndTerm(courseCode, term);

    if (sections.isEmpty()) {
        SectionInfo fallback;
        fallback.courseCode = courseCode;
        fallback.term = term;
        fallback.instructor = "TBA";
        fallback.instructionMode = "TBA";
        fallback.daysTimes = "TBA";
        fallback.room = "TBA";
        fallback.rating = 0.0;
        fallback.hasRating = false;
        fallback.inPerson = true;
        fallback.writingIntensive = courseHasWritingIntensiveSection(courseCode);

        outSection = fallback;
        return true;
    }

    const bool honorsPreferred =
        ui->honorsCheckBox->isChecked() &&
        isHonorsCandidate(courseCode);

    auto sectionIsHonors = [&](const SectionInfo &section) -> bool {
        return isHonorsSectionCode(section.section) ||
               section.courseCode.toUpper().endsWith('H');
    };

    auto modalityScore = [](const QString &instructionMode) -> int {
        const QString m = instructionMode.toLower();

        if (m.contains("online asynchronous") || m.contains("asynchronous")) return 300;
        if (m.contains("zoom") || m.contains("virtual")) return 200;
        if (m.contains("hybrid")) return 100;
        if (m.contains("in person")) return 0;
        return 0;
    };

    auto betterSection = [&](const SectionInfo &a, const SectionInfo &b) -> bool {
        const bool honorsA = sectionIsHonors(a);
        const bool honorsB = sectionIsHonors(b);

        if (honorsPreferred && honorsA != honorsB) {
            return honorsA;
        }

        const int modA = modalityScore(a.instructionMode);
        const int modB = modalityScore(b.instructionMode);

        if (modA != modB) {
            return modA > modB;
        }

        if (a.hasRating && b.hasRating && !qFuzzyCompare(a.rating, b.rating)) {
            return a.rating > b.rating;
        }

        if (a.hasRating != b.hasRating) {
            if (a.hasRating && a.rating > 4.0) return true;
            if (b.hasRating && b.rating > 4.0) return false;
        }

        const int linesA = a.daysTimes.count('\n') + 1;
        const int linesB = b.daysTimes.count('\n') + 1;
        if (linesA != linesB) {
            return linesA < linesB;
        }

        return a.daysTimes < b.daysTimes;
    };

    std::sort(sections.begin(), sections.end(), [&](const SectionInfo &a, const SectionInfo &b) {
        return betterSection(a, b);
    });

    for (const SectionInfo &candidate : sections) {
        bool conflict = false;

        for (const ScheduledCourse &existing : existingCourses) {
            if (sectionConflicts(candidate, existing.section)) {
                conflict = true;
                break;
            }
        }

        if (!conflict) {
            outSection = candidate;
            return true;
        }
    }

    return false;
}

int MainWindow::remainingDescendantsCount(const QString &courseCode,
                                          const QMap<QString, CourseNode> &graph,
                                          const QSet<QString> &remaining) const
{
    if (!graph.contains(courseCode)) {
        return 0;
    }

    QSet<QString> visited;
    QVector<QString> stack;
    stack.append(courseCode);

    int count = 0;

    while (!stack.isEmpty()) {
        const QString current = stack.back();
        stack.pop_back();

        if (!graph.contains(current)) {
            continue;
        }

        for (const QString &next : graph[current].outgoing) {
            if (visited.contains(next)) {
                continue;
            }

            visited.insert(next);

            if (remaining.contains(next)) {
                count++;
            }

            stack.append(next);
        }
    }

    return count;
}

bool MainWindow::isLastSchedulableSemester(const QString &term,
                                           const QSet<QString> &remaining,
                                           const QMap<QString, CourseNode> &graph,
                                           const QSet<QString> &completed) const
{
    QString next = nextTerm(term);

    // Look far enough ahead to cover at least 3 academic cycles
    for (int i = 0; i < 12; ++i) {
        if (termAllowedByFilters(next)) {
            for (const QString &code : remaining) {
                if (!graph.contains(code)) {
                    continue;
                }

                const CourseNode &node = graph[code];

                if (!prerequisitesSatisfied(node, completed)) {
                    continue;
                }

                if (courseAvailableInTerm(node.code, next)) {
                    return false;
                }
            }
        }

        next = nextTerm(next);
    }

    return true;
}

bool MainWindow::isHonorsSectionCode(const QString &sectionText) const
{
    const QString s = sectionText.toUpper().trimmed();

    if (s.contains("HON")) {
        return true;
    }

    QRegularExpression re1(R"((^|[\s-])H\d+($|[\s-]))");
    QRegularExpression re2(R"((^|[\s-])\d+H($|[\s-]))");
    QRegularExpression re3(R"((^|[\s-])[A-Z0-9]*H[A-Z0-9]*-)");
    return re1.match(s).hasMatch() || re2.match(s).hasMatch() || re3.match(s).hasMatch();
}

bool MainWindow::courseHasHonorsSectionInTerm(const QString &courseCode, const QString &term) const
{
    QSqlQuery query(m_db);
    query.prepare(
        "SELECT course_code, section, meeting_dates FROM sections "
        "WHERE course_code = :code OR course_code = :codeH"
        );
    query.bindValue(":code", courseCode);
    query.bindValue(":codeH", courseCode + "H");

    if (!query.exec()) {
        return false;
    }

    while (query.next()) {
        const QString rowCourseCode = query.value(0).toString().trimmed();
        const QString section = query.value(1).toString().trimmed();
        const QString meetingDates = query.value(2).toString().trimmed();

        const bool honorsRow =
            isHonorsSectionCode(section) ||
            rowCourseCode.toUpper().endsWith('H');

        if (detectTermFromMeetingDates(meetingDates) == term && honorsRow) {
            return true;
        }
    }

    return false;
}

bool MainWindow::equivalentBelongsToProgram(const QString &targetCourseCode, const QString &program) const
{
    if (targetCourseCode.isEmpty() || program.isEmpty()) {
        return false;
    }

    QSqlQuery query(m_db);
    query.prepare(
        "SELECT 1 FROM curricula "
        "WHERE course_code = :targetCode AND college_major = :program "
        "LIMIT 1"
        );
    query.bindValue(":targetCode", targetCourseCode);
    query.bindValue(":program", program);

    return query.exec() && query.next();
}

int MainWindow::countWritingIntensiveCourses(const QVector<SemesterPlan> &semesters) const
{
    int count = 0;

    for (const SemesterPlan &sem : semesters) {
        for (const ScheduledCourse &sc : sem.courses) {
            if (sc.writingIntensive) {
                count++;
            }
        }
    }

    return count;
}

bool MainWindow::semesterAlreadyHasWritingIntensive(const SemesterPlan &semester) const
{
    for (const ScheduledCourse &sc : semester.courses) {
        if (sc.writingIntensive) {
            return true;
        }
    }
    return false;
}

int MainWindow::countMajorHonorsCourses(const QVector<SemesterPlan> &semesters) const
{
    int count = 0;

    for (const SemesterPlan &sem : semesters) {
        for (const ScheduledCourse &sc : sem.courses) {
            if (sc.honorsTagged && isHonorsCandidate(sc.course.code)) {
                count++;
            }
        }
    }

    return count;
}

int MainWindow::countMajorHonorsCoursesInSemester(const SemesterPlan &semester) const
{
    int count = 0;

    for (const ScheduledCourse &sc : semester.courses) {
        if (sc.honorsTagged && isHonorsCandidate(sc.course.code)) {
            count++;
        }
    }

    return count;
}

bool MainWindow::isAssumedGeneralEducationInPerson(const QString &courseCode) const
{
    return !isStemCourse(courseCode);
}
