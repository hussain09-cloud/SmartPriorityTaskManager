#pragma once

#include "Task.h"
#include <QAbstractTableModel>
#include <vector>

namespace sptm {

class TaskTableModel : public QAbstractTableModel {
    Q_OBJECT

public:
    enum Column {
        ColDone = 0,
        ColSmartScore,
        ColTitle,
        ColCategory,
        ColUserPriority,
        ColDueDate,
        ColEstimate,
        ColCount
    };

    enum CustomRoles {
        TaskIdRole = Qt::UserRole + 1,
        TierRole,
        CompletedRole,
        NotesRole,
        TagsRole,
        SmartScoreRole,
        ExplanationRole,
        DueLabelRole,
        UserPriorityRole,
        RecurrenceRole
    };

    explicit TaskTableModel(QObject* parent = nullptr);

    void setTasks(const std::vector<Task>& tasks, const QDate& referenceDate);
    const Task* taskAt(int row) const;
    int rowOfId(const QString& id) const;

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    int columnCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const override;
    Qt::ItemFlags flags(const QModelIndex& index) const override;

private:
    std::vector<Task> m_tasks;
    QDate m_referenceDate;
};

} // namespace sptm
