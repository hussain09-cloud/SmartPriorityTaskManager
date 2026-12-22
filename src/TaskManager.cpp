#include "TaskManager.h"

#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QSet>
#include <QStandardPaths>
#include <QTextStream>
#include <algorithm>

namespace sptm {

TaskManager::TaskManager(QObject* parent)
    : QObject(parent) {
    const QString dataDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (!dataDir.isEmpty()) {
        m_storagePath = QDir(dataDir).filePath(QStringLiteral("tasks.json"));
    } else {
        m_storagePath = QStringLiteral("tasks.json");
    }
}

void TaskManager::setStoragePath(const QString& path) {
    m_storagePath = path;
}

void TaskManager::setReferenceDate(const QDate& date) {
    m_customReferenceDate = date;
    recalculateAllPriorities();
    emit tasksChanged();
}

QDate TaskManager::referenceDate() const {
    return m_customReferenceDate.isValid() ? m_customReferenceDate : QDate::currentDate();
}

void TaskManager::setWeights(const PriorityWeights& weights) {
    m_engine.setWeights(weights);
    recalculateAllPriorities();
    if (m_autoSave && !m_storagePath.isEmpty()) {
        saveToJson(m_storagePath);
    }
    emit tasksChanged();
    emit statusMessage(QStringLiteral("Updated smart priority scoring weights"));
}

void TaskManager::recalculateAllPriorities() {
    const QDate ref = referenceDate();
    for (Task& t : m_tasks) {
        m_engine.applyTo(t, ref);
    }
    sortTasks(m_tasks, SortMode::SmartPriorityDesc);
    m_metrics.vectorSize = m_tasks.size();
    m_metrics.vectorCapacity = m_tasks.capacity();
    m_metrics.undoDepth = m_undoStack.size();
    m_metrics.redoDepth = m_redoStack.size();
}

void TaskManager::pushUndoSnapshot(const QString& label) {
    if (m_undoStack.size() >= kMaxUndoHistory) {
        // Trim oldest by rebuilding (stack size is bounded at 40 so O(k) is negligible)
        std::stack<UndoSnapshot> temp;
        while (m_undoStack.size() > 1) {
            temp.push(std::move(m_undoStack.top()));
            m_undoStack.pop();
        }
        m_undoStack.pop(); // Drop oldest entry
        while (!temp.empty()) {
            m_undoStack.push(std::move(temp.top()));
            temp.pop();
        }
    }
    m_undoStack.push(UndoSnapshot{m_tasks, label});
    while (!m_redoStack.empty()) {
        m_redoStack.pop();
    }
}

void TaskManager::afterMutation(const QString& opDescription) {
    recalculateAllPriorities();
    m_metrics.lastOperation = opDescription;
    if (m_autoSave && !m_storagePath.isEmpty()) {
        saveToJson(m_storagePath);
    }
    emit tasksChanged();
    emit statusMessage(opDescription);
}

QString TaskManager::addTask(Task task) {
    if (task.id.isEmpty()) {
        task.id = Task::generateId();
    }
    if (!task.createdAt.isValid()) {
        task.createdAt = QDateTime::currentDateTime();
    }
    if (task.category.trimmed().isEmpty()) {
        task.category = QStringLiteral("General");
    }
    task.userPriority = qBound(1, task.userPriority, 5);
    task.estimatedMinutes = qMax(5, task.estimatedMinutes);

    pushUndoSnapshot(QStringLiteral("Add \"%1\"").arg(task.title));
    m_engine.applyTo(task, referenceDate());
    m_tasks.push_back(std::move(task));
    const QString createdId = m_tasks.back().id;
    const QString title = m_tasks.back().title;
    afterMutation(QStringLiteral("Added task \"%1\"").arg(title));
    return createdId;
}

bool TaskManager::updateTask(const Task& updated) {
    for (Task& t : m_tasks) {
        if (t.id == updated.id) {
            pushUndoSnapshot(QStringLiteral("Edit \"%1\"").arg(t.title));
            t = updated;
            t.userPriority = qBound(1, t.userPriority, 5);
            t.estimatedMinutes = qMax(5, t.estimatedMinutes);
            if (t.completed && !t.completedAt.isValid()) {
                t.completedAt = QDateTime::currentDateTime();
            } else if (!t.completed) {
                t.completedAt = QDateTime();
            }
            afterMutation(QStringLiteral("Updated task \"%1\"").arg(t.title));
            return true;
        }
    }
    return false;
}

bool TaskManager::removeTask(const QString& id) {
    for (auto it = m_tasks.begin(); it != m_tasks.end(); ++it) {
        if (it->id == id) {
            const QString title = it->title;
            pushUndoSnapshot(QStringLiteral("Delete \"%1\"").arg(title));
            m_tasks.erase(it);
            afterMutation(QStringLiteral("Deleted task \"%1\"").arg(title));
            return true;
        }
    }
    return false;
}

bool TaskManager::toggleComplete(const QString& id) {
    for (std::size_t i = 0; i < m_tasks.size(); ++i) {
        if (m_tasks[i].id == id) {
            const bool nextState = !m_tasks[i].completed;
            const QString title = m_tasks[i].title;
            const Recurrence rec = m_tasks[i].recurrence;
            pushUndoSnapshot(nextState ? QStringLiteral("Complete \"%1\"").arg(title)
                                       : QStringLiteral("Reopen \"%1\"").arg(title));
            m_tasks[i].completed = nextState;
            m_tasks[i].completedAt = nextState ? QDateTime::currentDateTime() : QDateTime();

            QString msg = nextState ? QStringLiteral("Completed \"%1\"").arg(title)
                                    : QStringLiteral("Reopened \"%1\"").arg(title);

            if (nextState && rec != Recurrence::None) {
                Task next = m_tasks[i];
                next.id = Task::generateId();
                next.completed = false;
                next.completedAt = QDateTime();
                next.createdAt = QDateTime::currentDateTime();
                next.dueDate = m_tasks[i].nextOccurrenceDate(referenceDate());
                const QString nextDue = next.dueDate.toString(QStringLiteral("MMM d, yyyy"));
                m_tasks.push_back(std::move(next));
                msg = QStringLiteral("Completed \"%1\" · Scheduled next %2 occurrence (%3)")
                          .arg(title, Task::recurrenceToKey(rec), nextDue);
            }

            afterMutation(msg);
            return true;
        }
    }
    return false;
}

bool TaskManager::moveTaskToTier(const QString& id, UrgencyTier targetTier) {
    const QDate ref = referenceDate();
    for (std::size_t i = 0; i < m_tasks.size(); ++i) {
        if (m_tasks[i].id == id) {
            if (targetTier == UrgencyTier::Completed) {
                if (!m_tasks[i].completed) {
                    return toggleComplete(id);
                }
                return false;
            }
            const QString title = m_tasks[i].title;
            pushUndoSnapshot(QStringLiteral("Move \"%1\" to %2").arg(title, PriorityEngine::tierDisplayName(targetTier)));
            m_tasks[i].completed = false;
            m_tasks[i].completedAt = QDateTime();
            switch (targetTier) {
            case UrgencyTier::Overdue:     m_tasks[i].dueDate = ref.addDays(-1); break;
            case UrgencyTier::DueToday:    m_tasks[i].dueDate = ref; break;
            case UrgencyTier::Approaching: m_tasks[i].dueDate = ref.addDays(2); break;
            case UrgencyTier::DueSoon:     m_tasks[i].dueDate = ref.addDays(5); break;
            case UrgencyTier::Scheduled:   m_tasks[i].dueDate = ref.addDays(7); break;
            default: break;
            }
            afterMutation(QStringLiteral("Moved \"%1\" to %2")
                              .arg(title, PriorityEngine::tierDisplayName(targetTier)));
            return true;
        }
    }
    return false;
}

bool TaskManager::duplicateTask(const QString& id, QString* newIdOut) {
    const Task* orig = findById(id);
    if (!orig) {
        return false;
    }
    Task copy = *orig;
    copy.id = Task::generateId();
    copy.title = orig->title + QStringLiteral(" (Copy)");
    copy.completed = false;
    copy.completedAt = QDateTime();
    copy.createdAt = QDateTime::currentDateTime();
    const QString createdId = addTask(std::move(copy));
    if (newIdOut) {
        *newIdOut = createdId;
    }
    return true;
}

int TaskManager::clearCompleted() {
    const auto newEnd = std::count_if(m_tasks.begin(), m_tasks.end(),
                                      [](const Task& t) { return t.completed; });
    if (newEnd == 0) {
        return 0;
    }
    pushUndoSnapshot(QStringLiteral("Clear %1 completed tasks").arg(newEnd));
    m_tasks.erase(
        std::remove_if(m_tasks.begin(), m_tasks.end(),
                       [](const Task& t) { return t.completed; }),
        m_tasks.end());
    afterMutation(QStringLiteral("Cleared %1 completed task(s)").arg(newEnd));
    return static_cast<int>(newEnd);
}

void TaskManager::clearAllTasks() {
    if (m_tasks.empty()) {
        return;
    }
    pushUndoSnapshot(QStringLiteral("Clear all tasks"));
    m_tasks.clear();
    afterMutation(QStringLiteral("Cleared all tasks"));
}

bool TaskManager::undo() {
    if (m_undoStack.empty()) {
        return false;
    }
    UndoSnapshot snap = std::move(m_undoStack.top());
    m_undoStack.pop();
    m_redoStack.push(UndoSnapshot{m_tasks, snap.label});
    m_tasks = std::move(snap.tasks);
    recalculateAllPriorities();
    m_metrics.lastOperation = QStringLiteral("Undo: %1").arg(snap.label);
    if (m_autoSave && !m_storagePath.isEmpty()) {
        saveToJson(m_storagePath);
    }
    emit tasksChanged();
    emit statusMessage(m_metrics.lastOperation);
    return true;
}

bool TaskManager::redo() {
    if (m_redoStack.empty()) {
        return false;
    }
    UndoSnapshot snap = std::move(m_redoStack.top());
    m_redoStack.pop();
    m_undoStack.push(UndoSnapshot{m_tasks, snap.label});
    m_tasks = std::move(snap.tasks);
    recalculateAllPriorities();
    m_metrics.lastOperation = QStringLiteral("Redo: %1").arg(snap.label);
    if (m_autoSave && !m_storagePath.isEmpty()) {
        saveToJson(m_storagePath);
    }
    emit tasksChanged();
    emit statusMessage(m_metrics.lastOperation);
    return true;
}

const Task* TaskManager::findById(const QString& id) const {
    for (const Task& t : m_tasks) {
        if (t.id == id) {
            return &t;
        }
    }
    return nullptr;
}

bool TaskManager::matchesSearch(const Task& task, const QString& query) {
    const QString needle = query.trimmed();
    if (needle.isEmpty()) {
        return true;
    }
    // Proposal Section 5.3: Linear search (case-insensitive string matching)
    if (task.title.contains(needle, Qt::CaseInsensitive)) return true;
    if (task.category.contains(needle, Qt::CaseInsensitive)) return true;
    if (task.notes.contains(needle, Qt::CaseInsensitive)) return true;
    if (task.priority.tierLabel.contains(needle, Qt::CaseInsensitive)) return true;
    for (const QString& tag : task.tags) {
        if (tag.contains(needle, Qt::CaseInsensitive)) return true;
    }
    return false;
}

void TaskManager::sortTasks(std::vector<Task>& list, SortMode sortMode) const {
    QElapsedTimer timer;
    timer.start();
    int comparisons = 0;

    // Proposal Section 5.1: Custom comparison sort using std::sort
    std::sort(list.begin(), list.end(),
              [sortMode, &comparisons](const Task& a, const Task& b) {
                  ++comparisons;
                  // Completed tasks always sink beneath pending tasks
                  if (a.completed != b.completed) {
                      return !a.completed;
                  }
                  if (a.completed && b.completed) {
                      return a.completedAt > b.completedAt;
                  }

                  switch (sortMode) {
                  case SortMode::SmartPriorityDesc:
                      if (a.priority.totalScore != b.priority.totalScore) {
                          return a.priority.totalScore > b.priority.totalScore;
                      }
                      if (a.dueDate.isValid() != b.dueDate.isValid()) {
                          return a.dueDate.isValid();
                      }
                      if (a.dueDate != b.dueDate) {
                          return a.dueDate < b.dueDate;
                      }
                      if (a.userPriority != b.userPriority) {
                          return a.userPriority > b.userPriority;
                      }
                      return a.title.compare(b.title, Qt::CaseInsensitive) < 0;

                  case SortMode::DueDateAsc:
                      if (a.dueDate.isValid() != b.dueDate.isValid()) {
                          return a.dueDate.isValid();
                      }
                      if (a.dueDate != b.dueDate) {
                          return a.dueDate < b.dueDate;
                      }
                      return a.priority.totalScore > b.priority.totalScore;

                  case SortMode::UserPriorityDesc:
                      if (a.userPriority != b.userPriority) {
                          return a.userPriority > b.userPriority;
                      }
                      return a.priority.totalScore > b.priority.totalScore;

                  case SortMode::EstimatedTimeAsc:
                      if (a.estimatedMinutes != b.estimatedMinutes) {
                          return a.estimatedMinutes < b.estimatedMinutes;
                      }
                      return a.priority.totalScore > b.priority.totalScore;

                  case SortMode::TitleAsc:
                      return a.title.compare(b.title, Qt::CaseInsensitive) < 0;

                  case SortMode::CreatedNewestDesc:
                      return a.createdAt > b.createdAt;
                  }
                  return a.priority.totalScore > b.priority.totalScore;
              });

    m_metrics.lastSortComparisons = comparisons;
    m_metrics.lastSortMicroseconds = timer.nsecsElapsed() / 1000.0;
}

std::vector<Task> TaskManager::queryTasks(const QString& searchText,
                                          ViewFilter viewFilter,
                                          const QString& categoryFilter,
                                          SortMode sortMode) const {
    QElapsedTimer searchTimer;
    searchTimer.start();

    std::vector<Task> result;
    result.reserve(m_tasks.size());
    int scanned = 0;

    const bool filterByCat = !categoryFilter.isEmpty() &&
                             categoryFilter.compare(QStringLiteral("All Categories"), Qt::CaseInsensitive) != 0 &&
                             categoryFilter.compare(QStringLiteral("All"), Qt::CaseInsensitive) != 0;

    // Linear scan + filter (Proposal Section 5.3)
    for (const Task& t : m_tasks) {
        ++scanned;

        if (filterByCat && t.category.compare(categoryFilter, Qt::CaseInsensitive) != 0) {
            continue;
        }

        bool passView = true;
        switch (viewFilter) {
        case ViewFilter::All:
            passView = true;
            break;
        case ViewFilter::Active:
            passView = !t.completed;
            break;
        case ViewFilter::Overdue:
            passView = !t.completed && t.priority.tier == UrgencyTier::Overdue;
            break;
        case ViewFilter::DueToday:
            passView = !t.completed && t.priority.tier == UrgencyTier::DueToday;
            break;
        case ViewFilter::Upcoming3Days:
            passView = !t.completed && t.dueDate.isValid() &&
                       t.priority.daysUntilDue >= 0 && t.priority.daysUntilDue <= 3;
            break;
        case ViewFilter::HighPriority:
            passView = !t.completed && (t.priority.totalScore >= 60 || t.userPriority >= 4);
            break;
        case ViewFilter::Completed:
            passView = t.completed;
            break;
        }
        if (!passView) {
            continue;
        }

        if (!matchesSearch(t, searchText)) {
            continue;
        }

        result.push_back(t);
    }

    m_metrics.lastSearchScanned = scanned;
    m_metrics.lastSearchMatched = static_cast<int>(result.size());
    m_metrics.lastSearchMicroseconds = searchTimer.nsecsElapsed() / 1000.0;

    sortTasks(result, sortMode);
    m_metrics.vectorSize = m_tasks.size();
    m_metrics.vectorCapacity = m_tasks.capacity();
    m_metrics.undoDepth = m_undoStack.size();
    m_metrics.redoDepth = m_redoStack.size();
    return result;
}

const Task* TaskManager::topFocusTask() const {
    const Task* best = nullptr;
    for (const Task& t : m_tasks) {
        if (t.completed) {
            continue;
        }
        if (!best || t.priority.totalScore > best->priority.totalScore) {
            best = &t;
        }
    }
    return best;
}

QStringList TaskManager::categories() const {
    QSet<QString> unique;
    for (const QString& def : Task::defaultCategories()) {
        unique.insert(def);
    }
    for (const Task& t : m_tasks) {
        if (!t.category.trimmed().isEmpty()) {
            unique.insert(t.category.trimmed());
        }
    }
    QStringList list = unique.values();
    std::sort(list.begin(), list.end(), [](const QString& a, const QString& b) {
        return a.compare(b, Qt::CaseInsensitive) < 0;
    });
    return list;
}

TaskStats TaskManager::computeStats() const {
    TaskStats s;
    const QDate ref = referenceDate();
    s.total = static_cast<int>(m_tasks.size());

    QMap<QDate, int> dayBuckets;
    for (int i = 0; i < 7; ++i) {
        dayBuckets.insert(ref.addDays(i), 0);
    }

    for (const Task& t : m_tasks) {
        s.byCategory[t.category] += 1;
        s.byTier[static_cast<int>(t.priority.tier)] += 1;

        if (t.completed) {
            ++s.completed;
            s.completedMinutes += t.estimatedMinutes;
        } else {
            ++s.pending;
            s.pendingMinutes += t.estimatedMinutes;
            s.pendingByCategory[t.category] += 1;

            if (t.priority.totalScore >= 60) {
                ++s.highScoreCount;
            }
            if (t.priority.tier == UrgencyTier::Overdue) {
                ++s.overdue;
            } else if (t.priority.tier == UrgencyTier::DueToday) {
                ++s.dueToday;
                ++s.upcoming3Days;
                ++s.dueThisWeek;
            } else if (t.priority.tier == UrgencyTier::Approaching) {
                ++s.upcoming3Days;
                ++s.dueThisWeek;
            } else if (t.priority.tier == UrgencyTier::DueSoon) {
                ++s.dueThisWeek;
            }

            if (t.dueDate.isValid() && dayBuckets.contains(t.dueDate)) {
                dayBuckets[t.dueDate] += 1;
            }
        }
    }

    for (int i = 0; i < 7; ++i) {
        const QDate d = ref.addDays(i);
        s.upcoming7Days.append(qMakePair(d, dayBuckets.value(d, 0)));
    }

    s.completionRate = s.total > 0 ? (100.0 * static_cast<double>(s.completed) / s.total) : 0.0;
    return s;
}

AlgorithmMetrics TaskManager::metrics() const {
    m_metrics.vectorSize = m_tasks.size();
    m_metrics.vectorCapacity = m_tasks.capacity();
    m_metrics.undoDepth = m_undoStack.size();
    m_metrics.redoDepth = m_redoStack.size();
    return m_metrics;
}

bool TaskManager::saveToJson(const QString& filePath, QString* errorMessage) const {
    const QString target = filePath.isEmpty() ? m_storagePath : filePath;
    if (target.isEmpty()) {
        if (errorMessage) *errorMessage = QStringLiteral("No file path specified.");
        return false;
    }

    const QFileInfo info(target);
    QDir().mkpath(info.absolutePath());

    QJsonObject root;
    root.insert(QStringLiteral("version"), 1);
    root.insert(QStringLiteral("app"), QStringLiteral("SmartPriorityTaskManager"));
    root.insert(QStringLiteral("savedAt"), QDateTime::currentDateTime().toString(Qt::ISODate));
    root.insert(QStringLiteral("weights"), m_engine.weights().toJson());

    QJsonArray arr;
    for (const Task& t : m_tasks) {
        arr.append(t.toJson());
    }
    root.insert(QStringLiteral("tasks"), arr);

    QSaveFile file(target);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        if (errorMessage) *errorMessage = file.errorString();
        return false;
    }

    const QJsonDocument doc(root);
    file.write(doc.toJson(QJsonDocument::Indented));
    if (!file.commit()) {
        if (errorMessage) *errorMessage = file.errorString();
        return false;
    }
    return true;
}

bool TaskManager::loadFromJson(const QString& filePath, QString* errorMessage) {
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        if (errorMessage) *errorMessage = file.errorString();
        return false;
    }

    const QByteArray raw = file.readAll();
    file.close();

    QJsonParseError parseError{};
    const QJsonDocument doc = QJsonDocument::fromJson(raw, &parseError);
    if (parseError.error != QJsonParseError::NoError || doc.isNull()) {
        if (errorMessage) *errorMessage = parseError.errorString();
        return false;
    }

    std::vector<Task> loaded;
    if (doc.isObject()) {
        const QJsonObject root = doc.object();
        if (root.contains(QStringLiteral("weights")) && root.value(QStringLiteral("weights")).isObject()) {
            m_engine.setWeights(PriorityWeights::fromJson(root.value(QStringLiteral("weights")).toObject()));
        }
        const QJsonArray arr = root.value(QStringLiteral("tasks")).toArray();
        loaded.reserve(static_cast<std::size_t>(arr.size()));
        for (const QJsonValue& val : arr) {
            if (val.isObject()) {
                loaded.push_back(Task::fromJson(val.toObject()));
            }
        }
    } else if (doc.isArray()) {
        const QJsonArray arr = doc.array();
        loaded.reserve(static_cast<std::size_t>(arr.size()));
        for (const QJsonValue& val : arr) {
            if (val.isObject()) {
                loaded.push_back(Task::fromJson(val.toObject()));
            }
        }
    }

    m_tasks = std::move(loaded);
    while (!m_undoStack.empty()) m_undoStack.pop();
    while (!m_redoStack.empty()) m_redoStack.pop();
    recalculateAllPriorities();
    m_metrics.lastOperation = QStringLiteral("Loaded %1 task(s) from JSON").arg(m_tasks.size());
    emit tasksChanged();
    emit statusMessage(m_metrics.lastOperation);
    return true;
}

int TaskManager::importFromJson(const QString& filePath, bool replaceExisting, QString* errorMessage) {
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        if (errorMessage) *errorMessage = file.errorString();
        return -1;
    }

    QJsonParseError parseError{};
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &parseError);
    file.close();
    if (parseError.error != QJsonParseError::NoError || doc.isNull()) {
        if (errorMessage) *errorMessage = parseError.errorString();
        return -1;
    }

    QJsonArray arr;
    if (doc.isObject()) {
        arr = doc.object().value(QStringLiteral("tasks")).toArray();
    } else if (doc.isArray()) {
        arr = doc.array();
    }

    pushUndoSnapshot(QStringLiteral("Import JSON tasks"));
    if (replaceExisting) {
        m_tasks.clear();
    }

    int count = 0;
    for (const QJsonValue& val : arr) {
        if (val.isObject()) {
            Task t = Task::fromJson(val.toObject());
            if (!replaceExisting) {
                t.id = Task::generateId();
            }
            m_tasks.push_back(std::move(t));
            ++count;
        }
    }

    afterMutation(QStringLiteral("Imported %1 task(s)").arg(count));
    return count;
}

bool TaskManager::exportToCsv(const QString& filePath, QString* errorMessage) const {
    QSaveFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        if (errorMessage) *errorMessage = file.errorString();
        return false;
    }

    auto csvEscape = [](QString s) {
        s.replace(QStringLiteral("\""), QStringLiteral("\"\""));
        return QStringLiteral("\"%1\"").arg(s);
    };

    QTextStream out(&file);
    out << "Title,Category,UserPriority,SmartScore,UrgencyTier,DueDate,EstMinutes,Recurrence,Status,Tags,Notes\n";
    for (const Task& t : m_tasks) {
        out << csvEscape(t.title) << ','
            << csvEscape(t.category) << ','
            << t.userPriority << ','
            << t.priority.totalScore << ','
            << csvEscape(t.priority.tierLabel) << ','
            << csvEscape(t.dueDate.isValid() ? t.dueDate.toString(Qt::ISODate) : QString()) << ','
            << t.estimatedMinutes << ','
            << csvEscape(Task::recurrenceToKey(t.recurrence)) << ','
            << csvEscape(t.completed ? QStringLiteral("Completed") : QStringLiteral("Pending")) << ','
            << csvEscape(t.tagsJoined()) << ','
            << csvEscape(t.notes) << '\n';
    }

    if (!file.commit()) {
        if (errorMessage) *errorMessage = file.errorString();
        return false;
    }
    return true;
}

void TaskManager::loadSampleTasks(bool replaceExisting) {
    const QDate today = referenceDate();
    const QDateTime now = QDateTime::currentDateTime();

    if (replaceExisting && !m_tasks.empty()) {
        pushUndoSnapshot(QStringLiteral("Load sample dataset"));
    }
    if (replaceExisting) {
        m_tasks.clear();
    }

    auto make = [&](const QString& title,
                    const QString& notes,
                    const QString& category,
                    const QStringList& tags,
                    int prio,
                    int dayOffset,
                    int estMin,
                    bool done = false,
                    Recurrence rec = Recurrence::None) {
        Task t;
        t.id = Task::generateId();
        t.title = title;
        t.notes = notes;
        t.category = category;
        t.tags = tags;
        t.userPriority = prio;
        t.dueDate = today.addDays(dayOffset);
        t.estimatedMinutes = estMin;
        t.completed = done;
        t.recurrence = rec;
        t.createdAt = now.addDays(-qMax(1, 6 - dayOffset));
        if (done) {
            t.completedAt = now.addSecs(-4 * 3600);
        }
        return t;
    };

    const std::vector<Task> samples = {
        make(QStringLiteral("Fix sorting bug in DSA Lab 7"),
             QStringLiteral("Edge case when vector contains duplicate smart scores; verify tie-breaker uses dueDate ascending."),
             QStringLiteral("Assignment"), {QStringLiteral("DSA"), QStringLiteral("C++")},
             5, -2, 60),
        make(QStringLiteral("Submit Database ER Diagram PDF"),
             QStringLiteral("Export normalized 3NF schema from draw.io and double-check foreign key cardinality labels."),
             QStringLiteral("Assignment"), {QStringLiteral("DBMS"), QStringLiteral("Submission")},
             4, -1, 35),
        make(QStringLiteral("Finalize Smart Priority Qt UI Demo"),
             QStringLiteral("Verify live search, dark mode stylesheet, drag-drop board, and Algorithm Inspector metrics before viva presentation."),
             QStringLiteral("Project"), {QStringLiteral("Qt"), QStringLiteral("SE-Project")},
             5, 0, 90),
        make(QStringLiteral("Email supervisor project progress log"),
             QStringLiteral("Send concise summary covering Phase 3 core logic completion and upcoming testing schedule."),
             QStringLiteral("Work"), {QStringLiteral("Quick"), QStringLiteral("Email")},
             3, 0, 15, false, Recurrence::Weekly),
        make(QStringLiteral("Revise Graph Traversal (BFS & DFS)"),
             QStringLiteral("Practice adjacency list implementations and trace time complexity O(V + E) for quiz."),
             QStringLiteral("Study"), {QStringLiteral("DSA"), QStringLiteral("Quiz")},
             4, 1, 75),
        make(QStringLiteral("Write unit tests for JSON save/load"),
             QStringLiteral("Test malformed JSON handling, empty task list, recurrence, and priority weight serialization."),
             QStringLiteral("Project"), {QStringLiteral("Testing"), QStringLiteral("C++")},
             4, 2, 45),
        make(QStringLiteral("Update GitHub README with screenshots"),
             QStringLiteral("Include build instructions for Qt Creator and CMake, plus DSA complexity comparison table."),
             QStringLiteral("Project"), {QStringLiteral("Docs"), QStringLiteral("GitHub")},
             3, 3, 25, false, Recurrence::Weekly),
        make(QStringLiteral("Prepare Operating Systems lecture notes"),
             QStringLiteral("Summarize CPU scheduling algorithms: FCFS, SJF, Round Robin, and Priority Scheduling."),
             QStringLiteral("Study"), {QStringLiteral("OS"), QStringLiteral("Notes")},
             3, 5, 60),
        make(QStringLiteral("Buy notebook and whiteboard markers"),
             QStringLiteral("Needed for tracing pointer and linked-list dry runs during exam prep."),
             QStringLiteral("Personal"), {QStringLiteral("Errand")},
             2, 4, 20),
        make(QStringLiteral("Evening 5km jog & stretch"),
             QStringLiteral("Keep energy high during project week."),
             QStringLiteral("Health"), {QStringLiteral("Fitness")},
             2, 1, 35, false, Recurrence::Daily),
        make(QStringLiteral("Archive semester 2 lecture slides"),
             QStringLiteral("Organize OOP and Discrete Structures folders into Google Drive backup."),
             QStringLiteral("Personal"), {QStringLiteral("Cleanup")},
             1, 10, 40, false, Recurrence::Monthly),
        make(QStringLiteral("Draft software architecture class diagram"),
             QStringLiteral("Completed Task, PriorityEngine, TaskManager, and MainWindow UML relationships."),
             QStringLiteral("Project"), {QStringLiteral("UML"), QStringLiteral("SE-Project")},
             4, -1, 50, true),
        make(QStringLiteral("Install Qt 6 & configure CMake kit"),
             QStringLiteral("Verified compiler, debugger, and minimal Widgets build run cleanly."),
             QStringLiteral("Project"), {QStringLiteral("Setup"), QStringLiteral("Qt")},
             3, -3, 30, true),
        make(QStringLiteral("Submit Linear Algebra problem set 4"),
             QStringLiteral("Eigenvalues and diagonalization proofs checked and uploaded."),
             QStringLiteral("Assignment"), {QStringLiteral("Math")},
             3, -2, 60, true)
    };

    for (const Task& t : samples) {
        m_tasks.push_back(t);
    }

    afterMutation(QStringLiteral("Loaded %1 sample tasks").arg(samples.size()));
}

} // namespace sptm
