#pragma once

#include "TaskManager.h"
#include "Theme.h"

#include <QMainWindow>

class QButtonGroup;
class QComboBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QScrollArea;
class QStackedWidget;
class QTableView;
class QVBoxLayout;
class QHBoxLayout;

namespace sptm {

class FocusTimerWidget;
class StatsChartWidget;
class TaskItemDelegate;
class TaskTableModel;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(TaskManager* manager, QWidget* parent = nullptr);

    void setThemeMode(ThemeMode mode);
    void setContentPage(int index); // 0=Table, 1=Board, 2=Analytics

private slots:
    void refreshAll();
    void onAddTask();
    void onQuickAddTask();
    void onEditSelectedTask();
    void onDeleteSelectedTask();
    void onToggleSelectedComplete();
    void onDuplicateSelectedTask();
    void onTableClicked(const QModelIndex& index);
    void onTableDoubleClicked(const QModelIndex& index);
    void onSelectionChanged();
    void onTableContextMenu(const QPoint& pos);
    void onOpenInspector();
    void onToggleTheme();
    void onExportCsv();
    void onExportJson();
    void onImportJson();
    void onLoadSampleData();
    void onClearCompleted();

private:
    void buildUi();
    QWidget* buildSidebar();
    QWidget* buildTopBar();
    QWidget* buildKpiRow();
    QWidget* buildTablePage();
    QWidget* buildBoardPage();
    QWidget* buildAnalyticsPage();
    void setupShortcuts();
    void applyTheme();
    void rebuildSidebarCategories();
    void rebuildBoardColumns(const std::vector<Task>& visibleTasks);
    void updateInspectorPanel(const Task* task);
    void updateKpis(const TaskStats& stats);
    void updateFocusCard();
    QString selectedTaskId() const;
    void editTaskById(const QString& id);

    TaskManager* m_manager;
    ThemeMode m_theme = ThemeMode::Light;
    ViewFilter m_viewFilter = ViewFilter::All;
    QString m_categoryFilter = QStringLiteral("All Categories");
    SortMode m_sortMode = SortMode::SmartPriorityDesc;
    QString m_lastSelectedId;

    // Sidebar controls
    QButtonGroup* m_navGroup = nullptr;
    QHash<int, QPushButton*> m_navButtons;
    QVBoxLayout* m_categoryListLayout = nullptr;
    FocusTimerWidget* m_focusWidget = nullptr;

    // Header / toolbar controls
    QLabel* m_viewTitleLbl = nullptr;
    QLabel* m_viewSubLbl = nullptr;
    QLineEdit* m_searchEdit = nullptr;
    QComboBox* m_sortCombo = nullptr;
    QPushButton* m_undoBtn = nullptr;
    QPushButton* m_redoBtn = nullptr;
    QPushButton* m_themeBtn = nullptr;
    QButtonGroup* m_pageSwitchGroup = nullptr;
    QStackedWidget* m_pages = nullptr;

    // KPI labels
    QLabel* m_kpiTotalLbl = nullptr;
    QLabel* m_kpiPendingLbl = nullptr;
    QLabel* m_kpiOverdueLbl = nullptr;
    QLabel* m_kpiCompletedLbl = nullptr;
    QLabel* m_kpiRateLbl = nullptr;
    QLabel* m_kpiPendingHoursLbl = nullptr;

    // Table view + inspector
    QLineEdit* m_quickTitleEdit = nullptr;
    QComboBox* m_quickCategoryCombo = nullptr;
    QComboBox* m_quickPrioCombo = nullptr;
    TaskTableModel* m_tableModel = nullptr;
    TaskItemDelegate* m_tableDelegate = nullptr;
    QTableView* m_tableView = nullptr;
    QLabel* m_emptyTableLbl = nullptr;
    QLabel* m_inspScoreLbl = nullptr;
    QLabel* m_inspTierLbl = nullptr;
    QLabel* m_inspTitleLbl = nullptr;
    QLabel* m_inspMetaLbl = nullptr;
    QLabel* m_inspFormulaLbl = nullptr;
    QLabel* m_inspNotesLbl = nullptr;
    QPushButton* m_inspCompleteBtn = nullptr;
    QPushButton* m_inspEditBtn = nullptr;
    QPushButton* m_inspDupBtn = nullptr;
    QPushButton* m_inspDeleteBtn = nullptr;

    // Board view
    QHBoxLayout* m_boardColumnsLayout = nullptr;

    // Analytics view
    StatsChartWidget* m_donutChart = nullptr;
    StatsChartWidget* m_categoryChart = nullptr;
    StatsChartWidget* m_urgencyChart = nullptr;
    StatsChartWidget* m_upcomingChart = nullptr;
    QLabel* m_analyticsSummaryLbl = nullptr;
};

} // namespace sptm
