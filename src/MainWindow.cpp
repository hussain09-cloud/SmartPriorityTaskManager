#include "MainWindow.h"
#include "AlgorithmInspectorDialog.h"
#include "FocusTimerWidget.h"
#include "StatsChartWidget.h"
#include "TaskDelegates.h"
#include "TaskDialog.h"
#include "TaskTableModel.h"
#include "UrgencyBoardWidgets.h"

#include <QApplication>
#include <QButtonGroup>
#include <QComboBox>
#include <QFileDialog>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMessageBox>
#include <QPushButton>
#include <QScrollArea>
#include <QSettings>
#include <QShortcut>
#include <QStackedWidget>
#include <QStatusBar>
#include <QTableView>
#include <QVBoxLayout>

namespace sptm {

static QString viewFilterTitle(ViewFilter f) {
    switch (f) {
    case ViewFilter::All:           return QStringLiteral("All Tasks");
    case ViewFilter::Active:        return QStringLiteral("Active Tasks");
    case ViewFilter::Overdue:       return QStringLiteral("Overdue Tasks");
    case ViewFilter::DueToday:      return QStringLiteral("Due Today");
    case ViewFilter::Upcoming3Days: return QStringLiteral("Next 3 Days");
    case ViewFilter::HighPriority:  return QStringLiteral("High Priority");
    case ViewFilter::Completed:     return QStringLiteral("Completed");
    }
    return QStringLiteral("All Tasks");
}

MainWindow::MainWindow(TaskManager* manager, QWidget* parent)
    : QMainWindow(parent), m_manager(manager) {
    setWindowTitle(QStringLiteral("Smart Priority Task Manager — C++ & Qt"));
    resize(1390, 840);
    setMinimumSize(980, 640);

    QSettings settings(QStringLiteral("SEProject"), QStringLiteral("SmartPriorityTaskManager"));
    m_theme = (settings.value(QStringLiteral("theme"), QStringLiteral("light")).toString() == QStringLiteral("dark"))
                  ? ThemeMode::Dark
                  : ThemeMode::Light;

    buildUi();
    setupShortcuts();
    applyTheme();

    connect(m_manager, &TaskManager::tasksChanged, this, &MainWindow::refreshAll);
    connect(m_manager, &TaskManager::statusMessage, this, [this](const QString& msg) {
        statusBar()->showMessage(msg, 4500);
    });

    refreshAll();
    statusBar()->showMessage(
        QStringLiteral("Auto-save enabled · JSON storage: %1").arg(m_manager->storagePath()), 5000);
}

void MainWindow::buildUi() {
    auto* central = new QWidget(this);
    auto* mainRow = new QHBoxLayout(central);
    mainRow->setContentsMargins(0, 0, 0, 0);
    mainRow->setSpacing(0);

    mainRow->addWidget(buildSidebar());

    auto* rightCol = new QVBoxLayout();
    rightCol->setContentsMargins(0, 0, 0, 0);
    rightCol->setSpacing(0);
    rightCol->addWidget(buildTopBar());

    auto* body = new QWidget(central);
    auto* bodyLayout = new QVBoxLayout(body);
    bodyLayout->setContentsMargins(18, 14, 18, 14);
    bodyLayout->setSpacing(12);

    bodyLayout->addWidget(buildKpiRow());

    // View switcher bar
    auto* switchRow = new QHBoxLayout();
    switchRow->setSpacing(8);
    auto* switchWrap = new QFrame(body);
    switchWrap->setObjectName(QStringLiteral("Card"));
    auto* swLayout = new QHBoxLayout(switchWrap);
    swLayout->setContentsMargins(4, 4, 4, 4);
    swLayout->setSpacing(4);

    m_pageSwitchGroup = new QButtonGroup(this);
    m_pageSwitchGroup->setExclusive(true);

    auto addSeg = [&](const QString& label, int idx) {
        auto* btn = new QPushButton(label, switchWrap);
        btn->setObjectName(QStringLiteral("SegButton"));
        btn->setCheckable(true);
        btn->setCursor(Qt::PointingHandCursor);
        m_pageSwitchGroup->addButton(btn, idx);
        swLayout->addWidget(btn);
        return btn;
    };
    addSeg(QStringLiteral("Priority Table"), 0)->setChecked(true);
    addSeg(QStringLiteral("Urgency Board"), 1);
    addSeg(QStringLiteral("Analytics && Insights"), 2);
    connect(m_pageSwitchGroup, &QButtonGroup::idClicked, this, &MainWindow::setContentPage);

    switchRow->addWidget(switchWrap);
    switchRow->addStretch();

    // Sort combo
    auto* sortLbl = new QLabel(QStringLiteral("Sort:"), body);
    m_sortCombo = new QComboBox(body);
    m_sortCombo->addItem(QStringLiteral("Smart Priority (High → Low)"), static_cast<int>(SortMode::SmartPriorityDesc));
    m_sortCombo->addItem(QStringLiteral("Due Date (Earliest First)"), static_cast<int>(SortMode::DueDateAsc));
    m_sortCombo->addItem(QStringLiteral("User Priority (P5 → P1)"), static_cast<int>(SortMode::UserPriorityDesc));
    m_sortCombo->addItem(QStringLiteral("Quickest First (Est. Min)"), static_cast<int>(SortMode::EstimatedTimeAsc));
    m_sortCombo->addItem(QStringLiteral("Title (A → Z)"), static_cast<int>(SortMode::TitleAsc));
    m_sortCombo->addItem(QStringLiteral("Recently Added"), static_cast<int>(SortMode::CreatedNewestDesc));
    connect(m_sortCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int idx) {
        m_sortMode = static_cast<SortMode>(m_sortCombo->itemData(idx).toInt());
        refreshAll();
    });
    switchRow->addWidget(sortLbl);
    switchRow->addWidget(m_sortCombo);

    // Data menu button
    auto* moreBtn = new QPushButton(QStringLiteral("Data ▾"), body);
    auto* dataMenu = new QMenu(moreBtn);
    dataMenu->addAction(QStringLiteral("Export Tasks to CSV..."), this, &MainWindow::onExportCsv);
    dataMenu->addAction(QStringLiteral("Export Backup JSON..."), this, &MainWindow::onExportJson);
    dataMenu->addAction(QStringLiteral("Import Tasks from JSON..."), this, &MainWindow::onImportJson);
    dataMenu->addSeparator();
    dataMenu->addAction(QStringLiteral("Load Sample Dataset"), this, &MainWindow::onLoadSampleData);
    dataMenu->addAction(QStringLiteral("Clear Completed Tasks"), this, &MainWindow::onClearCompleted);
    moreBtn->setMenu(dataMenu);
    switchRow->addWidget(moreBtn);

    bodyLayout->addLayout(switchRow);

    m_pages = new QStackedWidget(body);
    m_pages->addWidget(buildTablePage());
    m_pages->addWidget(buildBoardPage());
    m_pages->addWidget(buildAnalyticsPage());
    bodyLayout->addWidget(m_pages, 1);

    rightCol->addWidget(body, 1);
    mainRow->addLayout(rightCol, 1);
    setCentralWidget(central);
}

QWidget* MainWindow::buildSidebar() {
    auto* sidebar = new QFrame(this);
    sidebar->setObjectName(QStringLiteral("Sidebar"));
    sidebar->setFixedWidth(246);

    auto* layout = new QVBoxLayout(sidebar);
    layout->setContentsMargins(14, 16, 14, 14);
    layout->setSpacing(6);

    // Brand header
    auto* brandRow = new QHBoxLayout();
    brandRow->setSpacing(10);
    auto* logo = new QLabel(sidebar);
    logo->setAlignment(Qt::AlignCenter);
    logo->setFixedSize(38, 38);
    logo->setObjectName(QStringLiteral("BrandLogo"));
    const QPixmap iconPix(QStringLiteral(":/icons/app_icon.png"));
    if (!iconPix.isNull()) {
        logo->setPixmap(iconPix.scaled(38, 38, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    } else {
        logo->setText(QStringLiteral("SP"));
    }
    brandRow->addWidget(logo);

    auto* brandText = new QVBoxLayout();
    brandText->setSpacing(0);
    auto* brandTitle = new QLabel(QStringLiteral("Smart Priority"), sidebar);
    brandTitle->setObjectName(QStringLiteral("BrandTitle"));
    auto* brandSub = new QLabel(QStringLiteral("C++ & Qt Task Manager"), sidebar);
    brandSub->setObjectName(QStringLiteral("BrandSubtitle"));
    brandText->addWidget(brandTitle);
    brandText->addWidget(brandSub);
    brandRow->addLayout(brandText, 1);
    layout->addLayout(brandRow);
    layout->addSpacing(8);

    // Primary nav filters
    auto* viewsHeading = new QLabel(QStringLiteral("SMART VIEWS"), sidebar);
    viewsHeading->setObjectName(QStringLiteral("SectionHeading"));
    layout->addWidget(viewsHeading);

    m_navGroup = new QButtonGroup(this);
    m_navGroup->setExclusive(true);

    auto addNav = [&](ViewFilter f, const QString& label) {
        auto* btn = new QPushButton(label, sidebar);
        btn->setObjectName(QStringLiteral("NavButton"));
        btn->setCheckable(true);
        btn->setCursor(Qt::PointingHandCursor);
        m_navGroup->addButton(btn, static_cast<int>(f));
        m_navButtons.insert(static_cast<int>(f), btn);
        layout->addWidget(btn);
        return btn;
    };

    addNav(ViewFilter::All, QStringLiteral("All Tasks"))->setChecked(true);
    addNav(ViewFilter::Active, QStringLiteral("Active Queue"));
    addNav(ViewFilter::Overdue, QStringLiteral("Overdue"));
    addNav(ViewFilter::DueToday, QStringLiteral("Due Today"));
    addNav(ViewFilter::Upcoming3Days, QStringLiteral("Next 3 Days"));
    addNav(ViewFilter::HighPriority, QStringLiteral("High Priority"));
    addNav(ViewFilter::Completed, QStringLiteral("Completed"));

    connect(m_navGroup, &QButtonGroup::idClicked, this, [this](int id) {
        m_viewFilter = static_cast<ViewFilter>(id);
        refreshAll();
    });

    layout->addSpacing(8);
    auto* catHeading = new QLabel(QStringLiteral("CATEGORIES"), sidebar);
    catHeading->setObjectName(QStringLiteral("SectionHeading"));
    layout->addWidget(catHeading);

    auto* catContainer = new QWidget(sidebar);
    m_categoryListLayout = new QVBoxLayout(catContainer);
    m_categoryListLayout->setContentsMargins(0, 0, 0, 0);
    m_categoryListLayout->setSpacing(2);
    auto* catScroll = new QScrollArea(sidebar);
    catScroll->setWidgetResizable(true);
    catScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    catScroll->setWidget(catContainer);
    layout->addWidget(catScroll, 1);

    // Smart Focus Timer card at bottom of sidebar
    m_focusWidget = new FocusTimerWidget(sidebar);
    connect(m_focusWidget, &FocusTimerWidget::completeRequested, this, [this](const QString& id) {
        m_manager->toggleComplete(id);
    });
    layout->addWidget(m_focusWidget);

    return sidebar;
}

QWidget* MainWindow::buildTopBar() {
    auto* topBar = new QFrame(this);
    topBar->setObjectName(QStringLiteral("TopBar"));
    topBar->setFixedHeight(66);

    auto* row = new QHBoxLayout(topBar);
    row->setContentsMargins(18, 8, 18, 8);
    row->setSpacing(10);

    auto* titleCol = new QVBoxLayout();
    titleCol->setSpacing(1);
    m_viewTitleLbl = new QLabel(QStringLiteral("All Tasks"), topBar);
    QFont tf = m_viewTitleLbl->font();
    tf.setPointSize(14);
    tf.setBold(true);
    m_viewTitleLbl->setFont(tf);
    m_viewSubLbl = new QLabel(QStringLiteral("Sorted automatically by Smart Priority"), topBar);
    m_viewSubLbl->setObjectName(QStringLiteral("BrandSubtitle"));
    titleCol->addWidget(m_viewTitleLbl);
    titleCol->addWidget(m_viewSubLbl);
    row->addLayout(titleCol);
    row->addSpacing(12);

    m_searchEdit = new QLineEdit(topBar);
    m_searchEdit->setPlaceholderText(QStringLiteral("Search tasks, category, notes, #tags... (Ctrl+F)"));
    m_searchEdit->setClearButtonEnabled(true);
    m_searchEdit->setMinimumWidth(240);
    m_searchEdit->setMaximumWidth(380);
    connect(m_searchEdit, &QLineEdit::textChanged, this, &MainWindow::refreshAll);
    row->addWidget(m_searchEdit, 1);

    m_undoBtn = new QPushButton(QStringLiteral("Undo"), topBar);
    m_undoBtn->setToolTip(QStringLiteral("Undo last action (Ctrl+Z)"));
    connect(m_undoBtn, &QPushButton::clicked, this, [this]() { m_manager->undo(); });

    m_redoBtn = new QPushButton(QStringLiteral("Redo"), topBar);
    m_redoBtn->setToolTip(QStringLiteral("Redo action (Ctrl+Y)"));
    connect(m_redoBtn, &QPushButton::clicked, this, [this]() { m_manager->redo(); });

    auto* dsaBtn = new QPushButton(QStringLiteral("DSA Lab"), topBar);
    dsaBtn->setToolTip(QStringLiteral("Open Algorithm Inspector & Priority Weights (F1)"));
    connect(dsaBtn, &QPushButton::clicked, this, &MainWindow::onOpenInspector);

    m_themeBtn = new QPushButton(QStringLiteral("Dark"), topBar);
    m_themeBtn->setToolTip(QStringLiteral("Toggle Light / Dark theme (Ctrl+T)"));
    connect(m_themeBtn, &QPushButton::clicked, this, &MainWindow::onToggleTheme);

    auto* addBtn = new QPushButton(QStringLiteral("+ New Task"), topBar);
    addBtn->setObjectName(QStringLiteral("PrimaryButton"));
    addBtn->setCursor(Qt::PointingHandCursor);
    connect(addBtn, &QPushButton::clicked, this, &MainWindow::onAddTask);

    row->addWidget(m_undoBtn);
    row->addWidget(m_redoBtn);
    row->addWidget(dsaBtn);
    row->addWidget(m_themeBtn);
    row->addWidget(addBtn);

    return topBar;
}

QWidget* MainWindow::buildKpiRow() {
    auto* wrap = new QWidget(this);
    auto* row = new QHBoxLayout(wrap);
    row->setContentsMargins(0, 0, 0, 0);
    row->setSpacing(10);

    auto makeKpi = [&](const QString& title, QLabel** valOut, QLabel** subOut, const QString& name) {
        auto* card = new QFrame(wrap);
        card->setObjectName(QStringLiteral("KpiCard"));
        auto* vl = new QVBoxLayout(card);
        vl->setContentsMargins(14, 10, 14, 10);
        vl->setSpacing(2);
        auto* t = new QLabel(title, card);
        t->setObjectName(QStringLiteral("KpiTitle_") + name);
        QFont tf = t->font();
        tf.setPointSize(8);
        tf.setBold(true);
        t->setFont(tf);

        auto* v = new QLabel(QStringLiteral("0"), card);
        v->setObjectName(QStringLiteral("KpiVal_") + name);
        QFont vf = v->font();
        vf.setPointSize(16);
        vf.setBold(true);
        v->setFont(vf);

        auto* s = new QLabel(card);
        s->setObjectName(QStringLiteral("BrandSubtitle"));

        vl->addWidget(t);
        vl->addWidget(v);
        vl->addWidget(s);
        row->addWidget(card, 1);

        *valOut = v;
        if (subOut) *subOut = s;
    };

    QLabel *dummy1 = nullptr, *dummy2 = nullptr, *dummy3 = nullptr, *dummy4 = nullptr;
    makeKpi(QStringLiteral("TOTAL TASKS"), &m_kpiTotalLbl, &dummy1, QStringLiteral("total"));
    dummy1->setText(QStringLiteral("Stored in std::vector"));

    makeKpi(QStringLiteral("PENDING"), &m_kpiPendingLbl, &m_kpiPendingHoursLbl, QStringLiteral("pending"));

    makeKpi(QStringLiteral("OVERDUE"), &m_kpiOverdueLbl, &dummy2, QStringLiteral("overdue"));
    dummy2->setText(QStringLiteral("Escalated urgency boost"));

    makeKpi(QStringLiteral("COMPLETED"), &m_kpiCompletedLbl, &dummy3, QStringLiteral("completed"));
    dummy3->setText(QStringLiteral("Sorted below active queue"));

    makeKpi(QStringLiteral("COMPLETION RATE"), &m_kpiRateLbl, &dummy4, QStringLiteral("rate"));
    dummy4->setText(QStringLiteral("Live progress score"));

    return wrap;
}

QWidget* MainWindow::buildTablePage() {
    auto* page = new QWidget(this);
    auto* row = new QHBoxLayout(page);
    row->setContentsMargins(0, 0, 0, 0);
    row->setSpacing(12);

    // Table column
    auto* leftCol = new QVBoxLayout();
    leftCol->setContentsMargins(0, 0, 0, 0);
    leftCol->setSpacing(8);

    // Quick-Add bar (press Enter to add immediately)
    auto* quickCard = new QFrame(page);
    quickCard->setObjectName(QStringLiteral("Card"));
    auto* qRow = new QHBoxLayout(quickCard);
    qRow->setContentsMargins(8, 6, 8, 6);
    qRow->setSpacing(6);

    m_quickTitleEdit = new QLineEdit(quickCard);
    m_quickTitleEdit->setPlaceholderText(QStringLiteral("⚡ Quick add task (due tomorrow) — type title and press Enter..."));
    m_quickCategoryCombo = new QComboBox(quickCard);
    m_quickCategoryCombo->addItems(Task::defaultCategories());
    m_quickCategoryCombo->setFixedWidth(112);
    m_quickPrioCombo = new QComboBox(quickCard);
    m_quickPrioCombo->addItem(QStringLiteral("P1"), 1);
    m_quickPrioCombo->addItem(QStringLiteral("P2"), 2);
    m_quickPrioCombo->addItem(QStringLiteral("P3"), 3);
    m_quickPrioCombo->addItem(QStringLiteral("P4"), 4);
    m_quickPrioCombo->addItem(QStringLiteral("P5"), 5);
    m_quickPrioCombo->setCurrentIndex(2); // Default P3
    m_quickPrioCombo->setFixedWidth(76);
    auto* qAddBtn = new QPushButton(QStringLiteral("Add"), quickCard);
    qAddBtn->setObjectName(QStringLiteral("PrimaryButton"));
    qAddBtn->setCursor(Qt::PointingHandCursor);
    connect(m_quickTitleEdit, &QLineEdit::returnPressed, this, &MainWindow::onQuickAddTask);
    connect(qAddBtn, &QPushButton::clicked, this, &MainWindow::onQuickAddTask);

    qRow->addWidget(m_quickTitleEdit, 1);
    qRow->addWidget(m_quickCategoryCombo);
    qRow->addWidget(m_quickPrioCombo);
    qRow->addWidget(qAddBtn);
    leftCol->addWidget(quickCard);

    m_tableModel = new TaskTableModel(this);
    m_tableDelegate = new TaskItemDelegate(this);

    m_tableView = new QTableView(page);
    m_tableView->setModel(m_tableModel);
    m_tableView->setItemDelegate(m_tableDelegate);
    m_tableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_tableView->setSelectionMode(QAbstractItemView::SingleSelection);
    m_tableView->setAlternatingRowColors(true);
    m_tableView->setShowGrid(false);
    m_tableView->setMouseTracking(true);
    m_tableView->verticalHeader()->setVisible(false);
    m_tableView->verticalHeader()->setDefaultSectionSize(52);
    m_tableView->setContextMenuPolicy(Qt::CustomContextMenu);

    auto* hdr = m_tableView->horizontalHeader();
    hdr->setStretchLastSection(false);
    hdr->setSectionResizeMode(TaskTableModel::ColDone, QHeaderView::Fixed);
    hdr->setSectionResizeMode(TaskTableModel::ColSmartScore, QHeaderView::Fixed);
    hdr->setSectionResizeMode(TaskTableModel::ColTitle, QHeaderView::Stretch);
    hdr->setSectionResizeMode(TaskTableModel::ColCategory, QHeaderView::Fixed);
    hdr->setSectionResizeMode(TaskTableModel::ColUserPriority, QHeaderView::Fixed);
    hdr->setSectionResizeMode(TaskTableModel::ColDueDate, QHeaderView::Fixed);
    hdr->setSectionResizeMode(TaskTableModel::ColEstimate, QHeaderView::Fixed);

    m_tableView->setColumnWidth(TaskTableModel::ColDone, 46);
    m_tableView->setColumnWidth(TaskTableModel::ColSmartScore, 108);
    m_tableView->setColumnWidth(TaskTableModel::ColCategory, 108);
    m_tableView->setColumnWidth(TaskTableModel::ColUserPriority, 86);
    m_tableView->setColumnWidth(TaskTableModel::ColDueDate, 120);
    m_tableView->setColumnWidth(TaskTableModel::ColEstimate, 56);

    connect(m_tableView, &QTableView::clicked, this, &MainWindow::onTableClicked);
    connect(m_tableView, &QTableView::doubleClicked, this, &MainWindow::onTableDoubleClicked);
    connect(m_tableView->selectionModel(), &QItemSelectionModel::selectionChanged,
            this, &MainWindow::onSelectionChanged);
    connect(m_tableView, &QTableView::customContextMenuRequested,
            this, &MainWindow::onTableContextMenu);

    leftCol->addWidget(m_tableView, 1);

    m_emptyTableLbl = new QLabel(
        QStringLiteral("No tasks match your current filter. Click \"+ New Task\" or clear search."),
        page);
    m_emptyTableLbl->setAlignment(Qt::AlignCenter);
    m_emptyTableLbl->setObjectName(QStringLiteral("BrandSubtitle"));
    m_emptyTableLbl->setVisible(false);
    m_emptyTableLbl->setMinimumHeight(40);
    leftCol->addWidget(m_emptyTableLbl);

    row->addLayout(leftCol, 1);

    // Right-hand Inspector Panel (explains Smart Priority score transparently!)
    auto* insp = new QFrame(page);
    insp->setObjectName(QStringLiteral("InspectorPanel"));
    insp->setFixedWidth(292);
    auto* il = new QVBoxLayout(insp);
    il->setContentsMargins(16, 16, 16, 16);
    il->setSpacing(10);

    auto* inspHead = new QLabel(QStringLiteral("TASK INSPECTOR"), insp);
    QFont ihf = inspHead->font();
    ihf.setPointSize(8);
    ihf.setBold(true);
    inspHead->setFont(ihf);
    inspHead->setObjectName(QStringLiteral("BrandSubtitle"));
    il->addWidget(inspHead);

    auto* scoreRow = new QHBoxLayout();
    m_inspScoreLbl = new QLabel(QStringLiteral("--"), insp);
    m_inspScoreLbl->setAlignment(Qt::AlignCenter);
    m_inspScoreLbl->setFixedSize(62, 50);
    QFont isf = m_inspScoreLbl->font();
    isf.setPointSize(18);
    isf.setBold(true);
    m_inspScoreLbl->setFont(isf);

    auto* tierCol = new QVBoxLayout();
    tierCol->setSpacing(2);
    m_inspTierLbl = new QLabel(QStringLiteral("Select a task"), insp);
    QFont itf = m_inspTierLbl->font();
    itf.setBold(true);
    m_inspTierLbl->setFont(itf);
    auto* scoreHint = new QLabel(QStringLiteral("Smart Priority Score"), insp);
    scoreHint->setObjectName(QStringLiteral("BrandSubtitle"));
    tierCol->addWidget(m_inspTierLbl);
    tierCol->addWidget(scoreHint);

    scoreRow->addWidget(m_inspScoreLbl);
    scoreRow->addLayout(tierCol, 1);
    il->addLayout(scoreRow);

    m_inspTitleLbl = new QLabel(QStringLiteral("Click any task to inspect its exact urgency score breakdown."), insp);
    m_inspTitleLbl->setWordWrap(true);
    QFont titleF = m_inspTitleLbl->font();
    titleF.setPointSize(11);
    titleF.setBold(true);
    m_inspTitleLbl->setFont(titleF);
    il->addWidget(m_inspTitleLbl);

    m_inspMetaLbl = new QLabel(insp);
    m_inspMetaLbl->setWordWrap(true);
    m_inspMetaLbl->setObjectName(QStringLiteral("BrandSubtitle"));
    il->addWidget(m_inspMetaLbl);

    auto* formulaCard = new QFrame(insp);
    formulaCard->setObjectName(QStringLiteral("BoardCard"));
    auto* fl = new QVBoxLayout(formulaCard);
    fl->setContentsMargins(10, 9, 10, 9);
    fl->setSpacing(4);
    auto* flTitle = new QLabel(QStringLiteral("SCORE FORMULA BREAKDOWN"), formulaCard);
    flTitle->setFont(ihf);
    flTitle->setObjectName(QStringLiteral("BrandSubtitle"));
    m_inspFormulaLbl = new QLabel(QStringLiteral("—"), formulaCard);
    m_inspFormulaLbl->setWordWrap(true);
    fl->addWidget(flTitle);
    fl->addWidget(m_inspFormulaLbl);
    il->addWidget(formulaCard);

    auto* notesTitle = new QLabel(QStringLiteral("NOTES"), insp);
    notesTitle->setFont(ihf);
    notesTitle->setObjectName(QStringLiteral("BrandSubtitle"));
    il->addWidget(notesTitle);

    m_inspNotesLbl = new QLabel(QStringLiteral("No notes yet."), insp);
    m_inspNotesLbl->setWordWrap(true);
    m_inspNotesLbl->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    il->addWidget(m_inspNotesLbl, 1);

    // Quick action buttons
    m_inspCompleteBtn = new QPushButton(QStringLiteral("Mark Complete"), insp);
    m_inspCompleteBtn->setObjectName(QStringLiteral("PrimaryButton"));
    connect(m_inspCompleteBtn, &QPushButton::clicked, this, &MainWindow::onToggleSelectedComplete);
    il->addWidget(m_inspCompleteBtn);

    auto* subBtns = new QHBoxLayout();
    subBtns->setSpacing(6);
    m_inspEditBtn = new QPushButton(QStringLiteral("Edit"), insp);
    m_inspDupBtn = new QPushButton(QStringLiteral("Duplicate"), insp);
    m_inspDeleteBtn = new QPushButton(QStringLiteral("Delete"), insp);
    m_inspDeleteBtn->setObjectName(QStringLiteral("DangerButton"));
    connect(m_inspEditBtn, &QPushButton::clicked, this, &MainWindow::onEditSelectedTask);
    connect(m_inspDupBtn, &QPushButton::clicked, this, &MainWindow::onDuplicateSelectedTask);
    connect(m_inspDeleteBtn, &QPushButton::clicked, this, &MainWindow::onDeleteSelectedTask);
    subBtns->addWidget(m_inspEditBtn);
    subBtns->addWidget(m_inspDupBtn);
    subBtns->addWidget(m_inspDeleteBtn);
    il->addLayout(subBtns);

    row->addWidget(insp);
    return page;
}

QWidget* MainWindow::buildBoardPage() {
    auto* scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    auto* container = new QWidget(scroll);
    m_boardColumnsLayout = new QHBoxLayout(container);
    m_boardColumnsLayout->setContentsMargins(0, 0, 0, 4);
    m_boardColumnsLayout->setSpacing(8);
    scroll->setWidget(container);
    return scroll;
}

QWidget* MainWindow::buildAnalyticsPage() {
    auto* page = new QWidget(this);
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(12);

    auto* grid = new QGridLayout();
    grid->setSpacing(12);

    auto wrapChart = [&](const QString& title, const QString& sub, StatsChartWidget* chart) {
        auto* card = new QFrame(page);
        card->setObjectName(QStringLiteral("Card"));
        auto* vl = new QVBoxLayout(card);
        vl->setContentsMargins(14, 12, 14, 10);
        vl->setSpacing(2);
        auto* t = new QLabel(title, card);
        QFont tf = t->font();
        tf.setPointSize(11);
        tf.setBold(true);
        t->setFont(tf);
        auto* s = new QLabel(sub, card);
        s->setObjectName(QStringLiteral("BrandSubtitle"));
        vl->addWidget(t);
        vl->addWidget(s);
        vl->addWidget(chart, 1);
        return card;
    };

    m_donutChart = new StatsChartWidget(StatsChartWidget::ChartKind::CompletionDonut, page);
    m_categoryChart = new StatsChartWidget(StatsChartWidget::ChartKind::CategoryBars, page);
    m_urgencyChart = new StatsChartWidget(StatsChartWidget::ChartKind::UrgencyDistribution, page);
    m_upcomingChart = new StatsChartWidget(StatsChartWidget::ChartKind::Upcoming7Days, page);

    grid->addWidget(wrapChart(QStringLiteral("Completion Progress"),
                              QStringLiteral("Completed vs overdue, due today, and upcoming tasks"), m_donutChart), 0, 0);
    grid->addWidget(wrapChart(QStringLiteral("Workload by Category"),
                              QStringLiteral("Pending / total tasks across categories"), m_categoryChart), 0, 1);
    grid->addWidget(wrapChart(QStringLiteral("Urgency Tier Distribution"),
                              QStringLiteral("Automatic classification by Smart Priority Engine"), m_urgencyChart), 1, 0);
    grid->addWidget(wrapChart(QStringLiteral("7-Day Deadline Load"),
                              QStringLiteral("Pending tasks due across the next week"), m_upcomingChart), 1, 1);

    layout->addLayout(grid, 1);

    m_analyticsSummaryLbl = new QLabel(page);
    m_analyticsSummaryLbl->setObjectName(QStringLiteral("BrandSubtitle"));
    layout->addWidget(m_analyticsSummaryLbl);

    return page;
}

void MainWindow::setupShortcuts() {
    auto bind = [&](const QString& key, auto slot) {
        auto* sc = new QShortcut(QKeySequence(key), this);
        connect(sc, &QShortcut::activated, this, slot);
    };
    bind(QStringLiteral("Ctrl+N"), &MainWindow::onAddTask);
    bind(QStringLiteral("Ctrl+F"), [this]() { m_searchEdit->setFocus(); m_searchEdit->selectAll(); });
    bind(QStringLiteral("Ctrl+Z"), [this]() { m_manager->undo(); });
    bind(QStringLiteral("Ctrl+Y"), [this]() { m_manager->redo(); });
    bind(QStringLiteral("Ctrl+E"), &MainWindow::onEditSelectedTask);
    bind(QStringLiteral("Delete"), &MainWindow::onDeleteSelectedTask);
    bind(QStringLiteral("Ctrl+T"), &MainWindow::onToggleTheme);
    bind(QStringLiteral("F1"), &MainWindow::onOpenInspector);
}

void MainWindow::setThemeMode(ThemeMode mode) {
    m_theme = mode;
    QSettings settings(QStringLiteral("SEProject"), QStringLiteral("SmartPriorityTaskManager"));
    settings.setValue(QStringLiteral("theme"), m_theme == ThemeMode::Dark ? QStringLiteral("dark") : QStringLiteral("light"));
    applyTheme();
    refreshAll();
}

void MainWindow::setContentPage(int index) {
    if (index < 0 || index > 2) return;
    m_pages->setCurrentIndex(index);
    if (auto* btn = m_pageSwitchGroup->button(index)) {
        btn->setChecked(true);
    }
}

void MainWindow::applyTheme() {
    const ThemePalette p = Theme::palette(m_theme);
    qApp->setStyleSheet(Theme::styleSheet(m_theme));

    if (auto* logo = findChild<QLabel*>(QStringLiteral("BrandLogo"))) {
        if (logo->pixmap().isNull()) {
            logo->setStyleSheet(
                QStringLiteral("background-color: %1; color: %2; border-radius: 9px; font-weight: 800; font-size: 14px;")
                    .arg(p.accent.name(), p.accentText.name()));
        } else {
            logo->setStyleSheet(QStringLiteral("background: transparent; border: none;"));
        }
    }
    if (m_themeBtn) {
        m_themeBtn->setText(m_theme == ThemeMode::Dark ? QStringLiteral("Light") : QStringLiteral("Dark"));
    }
    if (m_tableDelegate) m_tableDelegate->setThemeMode(m_theme);
    if (m_donutChart) m_donutChart->setThemeMode(m_theme);
    if (m_categoryChart) m_categoryChart->setThemeMode(m_theme);
    if (m_urgencyChart) m_urgencyChart->setThemeMode(m_theme);
    if (m_upcomingChart) m_upcomingChart->setThemeMode(m_theme);

    auto styleKpi = [&](const QString& name, const QColor& col) {
        if (auto* v = findChild<QLabel*>(QStringLiteral("KpiVal_") + name)) {
            v->setStyleSheet(QStringLiteral("color: %1;").arg(col.name()));
        }
        if (auto* t = findChild<QLabel*>(QStringLiteral("KpiTitle_") + name)) {
            t->setStyleSheet(QStringLiteral("color: %1;").arg(p.textMuted.name()));
        }
    };
    styleKpi(QStringLiteral("total"), p.textPrimary);
    styleKpi(QStringLiteral("pending"), p.accent);
    styleKpi(QStringLiteral("overdue"), p.overdue);
    styleKpi(QStringLiteral("completed"), p.completed);
    styleKpi(QStringLiteral("rate"), p.approaching);
}

void MainWindow::refreshAll() {
    const TaskStats stats = m_manager->computeStats();
    updateKpis(stats);
    updateFocusCard();
    rebuildSidebarCategories();

    // Update nav badge text
    auto setNavText = [&](ViewFilter f, const QString& base, int count) {
        if (auto* b = m_navButtons.value(static_cast<int>(f), nullptr)) {
            b->setText(QStringLiteral("%1   (%2)").arg(base).arg(count));
        }
    };
    setNavText(ViewFilter::All, QStringLiteral("All Tasks"), stats.total);
    setNavText(ViewFilter::Active, QStringLiteral("Active Queue"), stats.pending);
    setNavText(ViewFilter::Overdue, QStringLiteral("Overdue"), stats.overdue);
    setNavText(ViewFilter::DueToday, QStringLiteral("Due Today"), stats.dueToday);
    setNavText(ViewFilter::Upcoming3Days, QStringLiteral("Next 3 Days"), stats.upcoming3Days);
    setNavText(ViewFilter::HighPriority, QStringLiteral("High Priority"), stats.highScoreCount);
    setNavText(ViewFilter::Completed, QStringLiteral("Completed"), stats.completed);

    m_undoBtn->setEnabled(m_manager->canUndo());
    m_redoBtn->setEnabled(m_manager->canRedo());

    const std::vector<Task> visible = m_manager->queryTasks(
        m_searchEdit->text(), m_viewFilter, m_categoryFilter, m_sortMode);

    QString title = viewFilterTitle(m_viewFilter);
    if (m_categoryFilter != QStringLiteral("All Categories")) {
        title += QStringLiteral(" · %1").arg(m_categoryFilter);
    }
    m_viewTitleLbl->setText(title);
    const AlgorithmMetrics met = m_manager->metrics();
    m_viewSubLbl->setText(
        QStringLiteral("%1 shown · sorted in %2 us (%3 comparisons)")
            .arg(visible.size())
            .arg(QString::number(met.lastSortMicroseconds, 'f', 1))
            .arg(met.lastSortComparisons));

    m_tableModel->setTasks(visible, m_manager->referenceDate());
    m_emptyTableLbl->setVisible(visible.empty());

    // Restore selection or pick first task
    int rowToSelect = -1;
    if (!m_lastSelectedId.isEmpty()) {
        rowToSelect = m_tableModel->rowOfId(m_lastSelectedId);
    }
    if (rowToSelect < 0 && !visible.empty()) {
        rowToSelect = 0;
    }
    if (rowToSelect >= 0) {
        m_tableView->selectRow(rowToSelect);
        updateInspectorPanel(m_tableModel->taskAt(rowToSelect));
        m_lastSelectedId = m_tableModel->taskAt(rowToSelect)->id;
    } else {
        updateInspectorPanel(nullptr);
    }

    rebuildBoardColumns(visible);

    m_donutChart->setStats(stats);
    m_categoryChart->setStats(stats);
    m_urgencyChart->setStats(stats);
    m_upcomingChart->setStats(stats);
    m_analyticsSummaryLbl->setText(
        QStringLiteral("Estimated pending effort: %1h %2m  ·  Completed effort: %3h %4m  ·  High-urgency tasks (score ≥ 60): %5")
            .arg(stats.pendingMinutes / 60).arg(stats.pendingMinutes % 60)
            .arg(stats.completedMinutes / 60).arg(stats.completedMinutes % 60)
            .arg(stats.highScoreCount));
}

void MainWindow::updateKpis(const TaskStats& stats) {
    m_kpiTotalLbl->setText(QString::number(stats.total));
    m_kpiPendingLbl->setText(QString::number(stats.pending));
    m_kpiPendingHoursLbl->setText(
        QStringLiteral("~%1h %2m estimated").arg(stats.pendingMinutes / 60).arg(stats.pendingMinutes % 60));
    m_kpiOverdueLbl->setText(QString::number(stats.overdue));
    m_kpiCompletedLbl->setText(QString::number(stats.completed));
    m_kpiRateLbl->setText(QStringLiteral("%1%").arg(qRound(stats.completionRate)));
}

void MainWindow::updateFocusCard() {
    const Task* top = m_manager->topFocusTask();
    if (top) {
        m_focusWidget->setTargetTask(top->id, top->title, top->priority.totalScore);
    } else {
        m_focusWidget->setTargetTask(QString(), QString(), 0);
    }
}

void MainWindow::rebuildSidebarCategories() {
    while (QLayoutItem* item = m_categoryListLayout->takeAt(0)) {
        if (QWidget* w = item->widget()) w->deleteLater();
        delete item;
    }

    const TaskStats stats = m_manager->computeStats();
    QStringList cats = {QStringLiteral("All Categories")};
    cats.append(m_manager->categories());

    for (const QString& cat : cats) {
        const bool isAll = (cat == QStringLiteral("All Categories"));
        const int count = isAll ? stats.total : stats.byCategory.value(cat, 0);
        if (!isAll && count == 0) continue;

        auto* btn = new QPushButton(QStringLiteral("%1   (%2)").arg(cat).arg(count));
        btn->setObjectName(QStringLiteral("NavButton"));
        btn->setCheckable(true);
        btn->setChecked(m_categoryFilter.compare(cat, Qt::CaseInsensitive) == 0);
        btn->setCursor(Qt::PointingHandCursor);
        if (!isAll) {
            const QColor c = Theme::categoryColor(cat, m_theme);
            btn->setStyleSheet(
                QStringLiteral("QPushButton#NavButton { border-left: 3px solid %1; border-radius: 5px; }")
                    .arg(btn->isChecked() ? c.name() : QStringLiteral("transparent")));
        }
        connect(btn, &QPushButton::clicked, this, [this, cat]() {
            m_categoryFilter = cat;
            refreshAll();
        });
        m_categoryListLayout->addWidget(btn);
    }
    m_categoryListLayout->addStretch();
}

void MainWindow::rebuildBoardColumns(const std::vector<Task>& visibleTasks) {
    while (QLayoutItem* item = m_boardColumnsLayout->takeAt(0)) {
        if (QWidget* w = item->widget()) w->deleteLater();
        delete item;
    }

    const ThemePalette p = Theme::palette(m_theme);
    struct ColDef { QString title; UrgencyTier matchA; UrgencyTier matchB; QColor accent; };
    const QVector<ColDef> cols = {
        {QStringLiteral("Overdue"), UrgencyTier::Overdue, UrgencyTier::Overdue, p.overdue},
        {QStringLiteral("Due Today"), UrgencyTier::DueToday, UrgencyTier::DueToday, p.dueToday},
        {QStringLiteral("Next 3 Days"), UrgencyTier::Approaching, UrgencyTier::Approaching, p.approaching},
        {QStringLiteral("Scheduled"), UrgencyTier::DueSoon, UrgencyTier::Scheduled, p.accent},
        {QStringLiteral("Completed"), UrgencyTier::Completed, UrgencyTier::Completed, p.completed}
    };

    for (const auto& def : cols) {
        auto* colFrame = new BoardColumnWidget(def.matchA, m_theme);
        connect(colFrame, &BoardColumnWidget::taskDropped, this,
                [this](const QString& taskId, UrgencyTier tier) {
                    m_lastSelectedId = taskId;
                    m_manager->moveTaskToTier(taskId, tier);
                });
        auto* colLayout = new QVBoxLayout(colFrame);
        colLayout->setContentsMargins(8, 10, 8, 10);
        colLayout->setSpacing(8);

        std::vector<Task> colTasks;
        for (const Task& t : visibleTasks) {
            if (t.priority.tier == def.matchA || t.priority.tier == def.matchB) {
                colTasks.push_back(t);
            }
        }

        auto* hdrRow = new QHBoxLayout();
        auto* dot = new QLabel(QStringLiteral("●"), colFrame);
        dot->setStyleSheet(QStringLiteral("color: %1; font-size: 11px;").arg(def.accent.name()));
        auto* titleLbl = new QLabel(def.title, colFrame);
        QFont hf = titleLbl->font();
        hf.setBold(true);
        titleLbl->setFont(hf);
        auto* cntLbl = new QLabel(QString::number(colTasks.size()), colFrame);
        cntLbl->setStyleSheet(
            QStringLiteral("background: %1; color: %2; padding: 2px 7px; border-radius: 9px; font-size: 11px; font-weight: 700;")
                .arg(p.surfaceAlt.name(), p.textMuted.name()));
        hdrRow->addWidget(dot);
        hdrRow->addWidget(titleLbl);
        hdrRow->addStretch();
        hdrRow->addWidget(cntLbl);
        colLayout->addLayout(hdrRow);

        auto* innerScroll = new QScrollArea(colFrame);
        innerScroll->setWidgetResizable(true);
        innerScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        auto* listHost = new QWidget(innerScroll);
        auto* listLayout = new QVBoxLayout(listHost);
        listLayout->setContentsMargins(0, 0, 2, 0);
        listLayout->setSpacing(8);

        if (colTasks.empty()) {
            auto* empty = new QLabel(QStringLiteral("Drop task here"), listHost);
            empty->setAlignment(Qt::AlignCenter);
            empty->setObjectName(QStringLiteral("BrandSubtitle"));
            empty->setMinimumHeight(48);
            listLayout->addWidget(empty);
        } else {
            for (const Task& t : colTasks) {
                auto* card = new BoardCardWidget(t.id, listHost);
                card->setToolTip(QStringLiteral("Drag to another column to reschedule or complete"));
                auto* cl = new QVBoxLayout(card);
                cl->setContentsMargins(10, 9, 10, 9);
                cl->setSpacing(5);

                auto* topR = new QHBoxLayout();
                auto* scoreBadge = new QLabel(
                    t.completed ? QStringLiteral("DONE") : QString::number(t.priority.totalScore), card);
                const QColor bg = Theme::tierSoftBg(t.priority.tier, m_theme);
                const QColor fg = Theme::tierColor(t.priority.tier, m_theme);
                scoreBadge->setStyleSheet(
                    QStringLiteral("background: %1; color: %2; padding: 2px 7px; border-radius: 8px; font-size: 11px; font-weight: 700;")
                        .arg(bg.name(), fg.name()));
                auto* catLbl = new QLabel(
                    t.recurrence != Recurrence::None
                        ? QStringLiteral("↻ %1").arg(t.category)
                        : t.category,
                    card);
                catLbl->setStyleSheet(
                    QStringLiteral("color: %1; font-size: 11px; font-weight: 700;")
                        .arg(Theme::categoryColor(t.category, m_theme).name()));
                topR->addWidget(scoreBadge);
                topR->addStretch();
                topR->addWidget(catLbl);
                cl->addLayout(topR);

                auto* nameLbl = new QLabel(t.title, card);
                nameLbl->setWordWrap(true);
                QFont nf = nameLbl->font();
                nf.setBold(!t.completed);
                nf.setStrikeOut(t.completed);
                nameLbl->setFont(nf);
                cl->addWidget(nameLbl);

                auto* footR = new QHBoxLayout();
                footR->setSpacing(4);
                auto* dueLbl = new QLabel(t.dueLabel(m_manager->referenceDate()), card);
                dueLbl->setStyleSheet(QStringLiteral("color: %1; font-size: 11px;").arg(fg.name()));
                auto* editBtn = new QPushButton(QStringLiteral("Edit"), card);
                editBtn->setStyleSheet(QStringLiteral("padding: 2px 6px; font-size: 11px;"));
                auto* doneBtn = new QPushButton(t.completed ? QStringLiteral("↺") : QStringLiteral("✓"), card);
                doneBtn->setStyleSheet(QStringLiteral("padding: 2px 6px; font-size: 11px;"));
                const QString id = t.id;
                connect(editBtn, &QPushButton::clicked, this, [this, id]() { editTaskById(id); });
                connect(doneBtn, &QPushButton::clicked, this, [this, id]() { m_manager->toggleComplete(id); });
                footR->addWidget(dueLbl);
                footR->addStretch();
                footR->addWidget(editBtn);
                footR->addWidget(doneBtn);
                cl->addLayout(footR);

                listLayout->addWidget(card);
            }
        }
        listLayout->addStretch();
        innerScroll->setWidget(listHost);
        colLayout->addWidget(innerScroll, 1);

        m_boardColumnsLayout->addWidget(colFrame, 1);
    }
}

void MainWindow::updateInspectorPanel(const Task* task) {
    const ThemePalette p = Theme::palette(m_theme);
    const bool has = (task != nullptr);
    m_inspCompleteBtn->setEnabled(has);
    m_inspEditBtn->setEnabled(has);
    m_inspDupBtn->setEnabled(has);
    m_inspDeleteBtn->setEnabled(has);

    if (!task) {
        m_inspScoreLbl->setText(QStringLiteral("--"));
        m_inspScoreLbl->setStyleSheet(
            QStringLiteral("background: %1; color: %2; border-radius: 10px;")
                .arg(p.surfaceAlt.name(), p.textMuted.name()));
        m_inspTierLbl->setText(QStringLiteral("No task selected"));
        m_inspTierLbl->setStyleSheet(QStringLiteral("color: %1;").arg(p.textMuted.name()));
        m_inspTitleLbl->setText(QStringLiteral("Select or add a task"));
        m_inspMetaLbl->setText(QString());
        m_inspFormulaLbl->setText(QStringLiteral("—"));
        m_inspNotesLbl->setText(QStringLiteral("Task details and notes appear here."));
        return;
    }

    const QColor fg = Theme::tierColor(task->priority.tier, m_theme);
    const QColor bg = Theme::tierSoftBg(task->priority.tier, m_theme);
    m_inspScoreLbl->setText(task->completed ? QStringLiteral("✓") : QString::number(task->priority.totalScore));
    m_inspScoreLbl->setStyleSheet(
        QStringLiteral("background: %1; color: %2; border-radius: 10px;").arg(bg.name(), fg.name()));
    m_inspTierLbl->setText(task->priority.tierLabel);
    m_inspTierLbl->setStyleSheet(QStringLiteral("color: %1;").arg(fg.name()));
    m_inspTitleLbl->setText(task->title);

    QString meta = QStringLiteral("Category: %1  ·  User Priority: P%2/5\nDue: %3 (%4)  ·  Est: %5 min")
                       .arg(task->category)
                       .arg(task->userPriority)
                       .arg(task->dueDate.isValid() ? task->dueDate.toString(QStringLiteral("MMM d, yyyy")) : QStringLiteral("None"))
                       .arg(task->dueLabel(m_manager->referenceDate()))
                       .arg(task->estimatedMinutes);
    if (task->recurrence != Recurrence::None) {
        meta += QStringLiteral("\nRepeat: ↻ %1 (auto-schedules next)").arg(task->recurrenceLabel());
    }
    if (!task->tags.isEmpty()) {
        meta += QStringLiteral("\nTags: %1").arg(task->tagsJoined());
    }
    m_inspMetaLbl->setText(meta);

    QString breakdown = QStringLiteral(
        "• User priority base: +%1\n"
        "• Deadline urgency boost: +%2\n"
        "• Overdue daily escalation: +%3\n"
        "• Quick-win bonus (≤30m): +%4\n"
        "────────────────────\n"
        "Total Smart Score: %5")
        .arg(task->priority.userPriorityPoints)
        .arg(task->priority.urgencyBoost)
        .arg(task->priority.overduePenalty)
        .arg(task->priority.quickWinBonus)
        .arg(task->priority.totalScore);
    if (task->completed) {
        breakdown = QStringLiteral("Completed tasks receive score 0 and stay archived below active priorities.");
    }
    m_inspFormulaLbl->setText(breakdown);
    m_inspNotesLbl->setText(task->notes.trimmed().isEmpty() ? QStringLiteral("No additional notes.") : task->notes);
    m_inspCompleteBtn->setText(task->completed ? QStringLiteral("Reopen Task") : QStringLiteral("Mark Complete"));
}

QString MainWindow::selectedTaskId() const {
    const auto rows = m_tableView->selectionModel()->selectedRows();
    if (rows.isEmpty()) return {};
    if (const Task* t = m_tableModel->taskAt(rows.first().row())) {
        return t->id;
    }
    return {};
}

void MainWindow::onSelectionChanged() {
    const auto rows = m_tableView->selectionModel()->selectedRows();
    if (rows.isEmpty()) {
        updateInspectorPanel(nullptr);
        return;
    }
    if (const Task* t = m_tableModel->taskAt(rows.first().row())) {
        m_lastSelectedId = t->id;
        updateInspectorPanel(t);
    }
}

void MainWindow::onTableClicked(const QModelIndex& index) {
    if (!index.isValid()) return;
    if (index.column() == TaskTableModel::ColDone) {
        if (const Task* t = m_tableModel->taskAt(index.row())) {
            m_lastSelectedId = t->id;
            m_manager->toggleComplete(t->id);
        }
    }
}

void MainWindow::onTableDoubleClicked(const QModelIndex& index) {
    if (!index.isValid() || index.column() == TaskTableModel::ColDone) return;
    if (const Task* t = m_tableModel->taskAt(index.row())) {
        editTaskById(t->id);
    }
}

void MainWindow::onTableContextMenu(const QPoint& pos) {
    const QModelIndex idx = m_tableView->indexAt(pos);
    if (!idx.isValid()) return;
    m_tableView->selectRow(idx.row());
    const Task* t = m_tableModel->taskAt(idx.row());
    if (!t) return;

    QMenu menu(this);
    menu.addAction(t->completed ? QStringLiteral("Reopen Task") : QStringLiteral("Mark Complete"),
                   this, &MainWindow::onToggleSelectedComplete);
    menu.addAction(QStringLiteral("Edit Task..."), this, &MainWindow::onEditSelectedTask);
    menu.addAction(QStringLiteral("Duplicate Task"), this, &MainWindow::onDuplicateSelectedTask);
    menu.addSeparator();
    menu.addAction(QStringLiteral("Delete Task"), this, &MainWindow::onDeleteSelectedTask);
    menu.exec(m_tableView->viewport()->mapToGlobal(pos));
}

void MainWindow::onAddTask() {
    TaskDialog dlg(m_manager->categories(), m_manager->weights(), m_theme,
                   m_manager->referenceDate(), nullptr, this);
    if (dlg.exec() == QDialog::Accepted) {
        m_lastSelectedId = m_manager->addTask(dlg.buildTask());
        refreshAll();
    }
}

void MainWindow::onQuickAddTask() {
    const QString title = m_quickTitleEdit->text().trimmed();
    if (title.isEmpty()) {
        return;
    }
    Task t;
    t.title = title;
    t.category = m_quickCategoryCombo->currentText();
    t.userPriority = m_quickPrioCombo->currentData().toInt();
    t.dueDate = m_manager->referenceDate().addDays(1);
    t.estimatedMinutes = 30;
    m_quickTitleEdit->clear();
    m_lastSelectedId = m_manager->addTask(std::move(t));
    refreshAll();
}

void MainWindow::editTaskById(const QString& id) {
    const Task* existing = m_manager->findById(id);
    if (!existing) return;
    TaskDialog dlg(m_manager->categories(), m_manager->weights(), m_theme,
                   m_manager->referenceDate(), existing, this);
    if (dlg.exec() == QDialog::Accepted) {
        m_lastSelectedId = id;
        m_manager->updateTask(dlg.buildTask());
    }
}

void MainWindow::onEditSelectedTask() {
    const QString id = selectedTaskId();
    if (!id.isEmpty()) editTaskById(id);
}

void MainWindow::onDeleteSelectedTask() {
    const QString id = selectedTaskId();
    if (id.isEmpty()) return;
    const Task* t = m_manager->findById(id);
    if (!t) return;
    const auto ans = QMessageBox::question(
        this, QStringLiteral("Delete Task"),
        QStringLiteral("Delete \"%1\"?\n(You can undo this with Ctrl+Z.)").arg(t->title));
    if (ans == QMessageBox::Yes) {
        m_manager->removeTask(id);
    }
}

void MainWindow::onToggleSelectedComplete() {
    const QString id = selectedTaskId();
    if (!id.isEmpty()) {
        m_lastSelectedId = id;
        m_manager->toggleComplete(id);
    }
}

void MainWindow::onDuplicateSelectedTask() {
    const QString id = selectedTaskId();
    if (id.isEmpty()) return;
    QString newId;
    if (m_manager->duplicateTask(id, &newId)) {
        m_lastSelectedId = newId;
        refreshAll();
    }
}

void MainWindow::onOpenInspector() {
    AlgorithmInspectorDialog dlg(m_manager, m_theme, this);
    dlg.exec();
}

void MainWindow::onToggleTheme() {
    setThemeMode(m_theme == ThemeMode::Light ? ThemeMode::Dark : ThemeMode::Light);
}

void MainWindow::onExportCsv() {
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("Export Tasks to CSV"),
        QStringLiteral("smart_priority_tasks.csv"), QStringLiteral("CSV Files (*.csv)"));
    if (path.isEmpty()) return;
    QString err;
    if (m_manager->exportToCsv(path, &err)) {
        statusBar()->showMessage(QStringLiteral("Exported CSV to %1").arg(path), 5000);
    } else {
        QMessageBox::warning(this, QStringLiteral("Export Failed"), err);
    }
}

void MainWindow::onExportJson() {
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("Export JSON Backup"),
        QStringLiteral("smart_priority_tasks.json"), QStringLiteral("JSON Files (*.json)"));
    if (path.isEmpty()) return;
    QString err;
    if (m_manager->saveToJson(path, &err)) {
        statusBar()->showMessage(QStringLiteral("Saved JSON backup to %1").arg(path), 5000);
    } else {
        QMessageBox::warning(this, QStringLiteral("Export Failed"), err);
    }
}

void MainWindow::onImportJson() {
    const QString path = QFileDialog::getOpenFileName(
        this, QStringLiteral("Import Tasks from JSON"), QString(), QStringLiteral("JSON Files (*.json)"));
    if (path.isEmpty()) return;
    QString err;
    const int n = m_manager->importFromJson(path, false, &err);
    if (n < 0) {
        QMessageBox::warning(this, QStringLiteral("Import Failed"), err);
    } else {
        statusBar()->showMessage(QStringLiteral("Imported %1 task(s) from %2").arg(n).arg(path), 5000);
    }
}

void MainWindow::onLoadSampleData() {
    const auto ans = QMessageBox::question(
        this, QStringLiteral("Load Sample Dataset"),
        QStringLiteral("Replace current tasks with 14 realistic student & SE project tasks?\n(You can undo with Ctrl+Z.)"));
    if (ans == QMessageBox::Yes) {
        m_manager->loadSampleTasks(true);
    }
}

void MainWindow::onClearCompleted() {
    const int n = m_manager->clearCompleted();
    if (n == 0) {
        statusBar()->showMessage(QStringLiteral("No completed tasks to clear."), 3500);
    }
}

} // namespace sptm
