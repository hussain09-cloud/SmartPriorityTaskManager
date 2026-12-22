#include "TaskTableModel.h"

namespace sptm {

TaskTableModel::TaskTableModel(QObject* parent)
    : QAbstractTableModel(parent), m_referenceDate(QDate::currentDate()) {}

void TaskTableModel::setTasks(const std::vector<Task>& tasks, const QDate& referenceDate) {
    beginResetModel();
    m_tasks = tasks;
    m_referenceDate = referenceDate.isValid() ? referenceDate : QDate::currentDate();
    endResetModel();
}

const Task* TaskTableModel::taskAt(int row) const {
    if (row < 0 || static_cast<std::size_t>(row) >= m_tasks.size()) {
        return nullptr;
    }
    return &m_tasks[static_cast<std::size_t>(row)];
}

int TaskTableModel::rowOfId(const QString& id) const {
    for (std::size_t i = 0; i < m_tasks.size(); ++i) {
        if (m_tasks[i].id == id) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

int TaskTableModel::rowCount(const QModelIndex& parent) const {
    if (parent.isValid()) return 0;
    return static_cast<int>(m_tasks.size());
}

int TaskTableModel::columnCount(const QModelIndex& parent) const {
    if (parent.isValid()) return 0;
    return ColCount;
}

QVariant TaskTableModel::data(const QModelIndex& index, int role) const {
    if (!index.isValid() || index.row() < 0 ||
        static_cast<std::size_t>(index.row()) >= m_tasks.size()) {
        return {};
    }

    const Task& t = m_tasks[static_cast<std::size_t>(index.row())];

    if (role == TaskIdRole)       return t.id;
    if (role == TierRole)         return static_cast<int>(t.priority.tier);
    if (role == CompletedRole)    return t.completed;
    if (role == NotesRole)        return t.notes;
    if (role == TagsRole)         return t.tags;
    if (role == SmartScoreRole)   return t.priority.totalScore;
    if (role == ExplanationRole)  return t.priority.explanation;
    if (role == DueLabelRole)     return t.dueLabel(m_referenceDate);
    if (role == UserPriorityRole) return t.userPriority;
    if (role == RecurrenceRole)   return t.recurrenceLabel();

    if (role == Qt::ToolTipRole) {
        QString tip = QStringLiteral("<b>%1</b><br/>%2").arg(t.title.toHtmlEscaped(), t.priority.explanation.toHtmlEscaped());
        if (!t.notes.trimmed().isEmpty()) {
            tip += QStringLiteral("<br/><i>%1</i>").arg(t.notes.left(180).toHtmlEscaped());
        }
        return tip;
    }

    if (role == Qt::DisplayRole) {
        switch (index.column()) {
        case ColDone:         return QString();
        case ColSmartScore:   return t.completed ? QStringLiteral("Done") : QString::number(t.priority.totalScore);
        case ColTitle:        return t.title;
        case ColCategory:     return t.category;
        case ColUserPriority: return QStringLiteral("P%1").arg(t.userPriority);
        case ColDueDate:      return t.dueLabel(m_referenceDate);
        case ColEstimate:     return QStringLiteral("%1m").arg(t.estimatedMinutes);
        default:              return {};
        }
    }

    if (role == Qt::TextAlignmentRole) {
        if (index.column() == ColDone || index.column() == ColSmartScore ||
            index.column() == ColCategory || index.column() == ColUserPriority ||
            index.column() == ColDueDate || index.column() == ColEstimate) {
            return Qt::AlignCenter;
        }
        return static_cast<int>(Qt::AlignVCenter | Qt::AlignLeft);
    }

    return {};
}

QVariant TaskTableModel::headerData(int section, Qt::Orientation orientation, int role) const {
    if (orientation != Qt::Horizontal || role != Qt::DisplayRole) {
        return {};
    }
    switch (section) {
    case ColDone:         return QString();
    case ColSmartScore:   return QStringLiteral("Smart Score");
    case ColTitle:        return QStringLiteral("Task");
    case ColCategory:     return QStringLiteral("Category");
    case ColUserPriority: return QStringLiteral("Priority");
    case ColDueDate:      return QStringLiteral("Due Date");
    case ColEstimate:     return QStringLiteral("Est.");
    default:              return {};
    }
}

Qt::ItemFlags TaskTableModel::flags(const QModelIndex& index) const {
    if (!index.isValid()) return Qt::NoItemFlags;
    return Qt::ItemIsEnabled | Qt::ItemIsSelectable;
}

} // namespace sptm
