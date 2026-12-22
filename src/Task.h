#pragma once

#include <QDate>
#include <QDateTime>
#include <QJsonObject>
#include <QString>
#include <QStringList>

namespace sptm {

enum class UrgencyTier {
    Completed = 0,
    Scheduled,
    DueSoon,    // Due within 4-7 days
    Approaching,// Due within 1-3 days
    DueToday,   // Due today
    Overdue     // Past due date
};

enum class Recurrence {
    None = 0,
    Daily,
    Weekly,
    Monthly
};

struct PriorityBreakdown {
    int userPriorityPoints = 0;  // userPriority * baseMultiplier
    int urgencyBoost = 0;        // Rule-based deadline boost
    int overduePenalty = 0;      // Extra boost per overdue day (capped)
    int quickWinBonus = 0;       // Small optional boost for short tasks (<= 30m)
    int totalScore = 0;          // Final smart priority score
    int daysUntilDue = 0;        // Negative means overdue
    UrgencyTier tier = UrgencyTier::Scheduled;
    QString tierLabel;
    QString explanation;
};

struct Task {
    QString id;
    QString title;               // Primary task description / title
    QString notes;               // Optional extra details
    QString category = QStringLiteral("Study");
    QStringList tags;
    int userPriority = 3;        // 1 (Lowest) to 5 (Critical)
    QDate dueDate;
    bool completed = false;
    int estimatedMinutes = 45;
    Recurrence recurrence = Recurrence::None;
    QDateTime createdAt;
    QDateTime completedAt;       // Invalid when not completed

    // Cached/computed priority breakdown updated by PriorityEngine
    PriorityBreakdown priority;

    QJsonObject toJson() const;
    static Task fromJson(const QJsonObject& obj);

    QString dueLabel(const QDate& referenceDate = QDate::currentDate()) const;
    QString recurrenceLabel() const;
    QDate nextOccurrenceDate(const QDate& referenceDate = QDate::currentDate()) const;
    static QString recurrenceToKey(Recurrence r);
    static Recurrence recurrenceFromKey(const QString& key);
    QString tagsJoined() const;
    static QString generateId();
    static QStringList defaultCategories();
};

} // namespace sptm
