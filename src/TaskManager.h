#pragma once

#include "PriorityEngine.h"
#include "Task.h"

#include <QMap>
#include <QObject>
#include <QString>
#include <QStringList>
#include <stack>
#include <vector>

namespace sptm {

enum class SortMode {
    SmartPriorityDesc = 0,
    DueDateAsc,
    UserPriorityDesc,
    EstimatedTimeAsc,
    TitleAsc,
    CreatedNewestDesc
};

enum class ViewFilter {
    All = 0,
    Active,
    Overdue,
    DueToday,
    Upcoming3Days,
    HighPriority,
    Completed
};

struct TaskStats {
    int total = 0;
    int pending = 0;
    int completed = 0;
    int overdue = 0;
    int dueToday = 0;
    int upcoming3Days = 0;
    int dueThisWeek = 0;
    int highScoreCount = 0;        // Active tasks with smartScore >= 60
    int pendingMinutes = 0;
    int completedMinutes = 0;
    double completionRate = 0.0;   // 0..100
    QMap<QString, int> byCategory;
    QMap<QString, int> pendingByCategory;
    QMap<int, int> byTier;         // UrgencyTier -> count
    QVector<QPair<QDate, int>> upcoming7Days; // Date -> pending count
};

/**
 * Live metrics captured during DSA operations so the UI's Algorithm Inspector
 * can demonstrate real runtime behavior of std::vector, std::sort, and linear search.
 */
struct AlgorithmMetrics {
    std::size_t vectorSize = 0;
    std::size_t vectorCapacity = 0;
    int lastSortComparisons = 0;
    double lastSortMicroseconds = 0.0;
    int lastSearchScanned = 0;
    int lastSearchMatched = 0;
    double lastSearchMicroseconds = 0.0;
    std::size_t undoDepth = 0;
    std::size_t redoDepth = 0;
    QString lastOperation = QStringLiteral("Initialized");
};

class TaskManager : public QObject {
    Q_OBJECT

public:
    explicit TaskManager(QObject* parent = nullptr);

    // File persistence (JSON)
    QString storagePath() const { return m_storagePath; }
    void setStoragePath(const QString& path);
    bool loadFromJson(const QString& filePath, QString* errorMessage = nullptr);
    bool saveToJson(const QString& filePath = QString(), QString* errorMessage = nullptr) const;
    bool exportToCsv(const QString& filePath, QString* errorMessage = nullptr) const;
    int importFromJson(const QString& filePath, bool replaceExisting, QString* errorMessage = nullptr);
    void setAutoSave(bool enabled) { m_autoSave = enabled; }
    bool autoSave() const { return m_autoSave; }

    // Reference date (injectable for deterministic unit tests)
    void setReferenceDate(const QDate& date);
    QDate referenceDate() const;

    // Priority engine weights
    PriorityWeights weights() const { return m_engine.weights(); }
    void setWeights(const PriorityWeights& weights);

    // CRUD operations (all push snapshots onto the Undo stack)
    QString addTask(Task task);
    bool updateTask(const Task& updated);
    bool removeTask(const QString& id);
    bool toggleComplete(const QString& id);
    bool moveTaskToTier(const QString& id, UrgencyTier targetTier);
    bool duplicateTask(const QString& id, QString* newIdOut = nullptr);
    int clearCompleted();
    void loadSampleTasks(bool replaceExisting = true);
    void clearAllTasks();

    // Undo / Redo using std::stack (DSA bonus extension)
    bool canUndo() const { return !m_undoStack.empty(); }
    bool canRedo() const { return !m_redoStack.empty(); }
    bool undo();
    bool redo();

    // Accessors
    const std::vector<Task>& allTasks() const { return m_tasks; }
    const Task* findById(const QString& id) const;
    std::vector<Task> queryTasks(const QString& searchText,
                                 ViewFilter viewFilter,
                                 const QString& categoryFilter,
                                 SortMode sortMode) const;
    const Task* topFocusTask() const;
    QStringList categories() const;
    TaskStats computeStats() const;
    AlgorithmMetrics metrics() const;

    // Explicit helper exposing linear search (Proposal Section 5.3)
    static bool matchesSearch(const Task& task, const QString& query);

    // Force recalculation (e.g., when midnight passes)
    void recalculateAllPriorities();

signals:
    void tasksChanged();
    void statusMessage(const QString& message);

private:
    struct UndoSnapshot {
        std::vector<Task> tasks;
        QString label;
    };

    void pushUndoSnapshot(const QString& label);
    void afterMutation(const QString& opDescription);
    void sortTasks(std::vector<Task>& list, SortMode sortMode) const;

    // Dynamic array (Proposal Section 5.4)
    std::vector<Task> m_tasks;

    // Two-stack Undo/Redo history
    std::stack<UndoSnapshot> m_undoStack;
    std::stack<UndoSnapshot> m_redoStack;
    static constexpr std::size_t kMaxUndoHistory = 40;

    PriorityEngine m_engine;
    QDate m_customReferenceDate; // Invalid => use QDate::currentDate()
    QString m_storagePath;
    bool m_autoSave = true;

    mutable AlgorithmMetrics m_metrics;
};

} // namespace sptm
