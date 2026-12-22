#include "PriorityEngine.h"

#include <QtGlobal>

namespace sptm {

QJsonObject PriorityWeights::toJson() const {
    QJsonObject obj;
    obj.insert(QStringLiteral("baseMultiplier"), baseMultiplier);
    obj.insert(QStringLiteral("overdueBaseBoost"), overdueBaseBoost);
    obj.insert(QStringLiteral("overduePerDayPenalty"), overduePerDayPenalty);
    obj.insert(QStringLiteral("maxOverduePenalty"), maxOverduePenalty);
    obj.insert(QStringLiteral("dueTodayBoost"), dueTodayBoost);
    obj.insert(QStringLiteral("dueSoon3DaysBoost"), dueSoon3DaysBoost);
    obj.insert(QStringLiteral("dueWithin7DaysBoost"), dueWithin7DaysBoost);
    obj.insert(QStringLiteral("dueWithin14DaysBoost"), dueWithin14DaysBoost);
    obj.insert(QStringLiteral("enableQuickWinBonus"), enableQuickWinBonus);
    obj.insert(QStringLiteral("quickWinBonusPoints"), quickWinBonusPoints);
    return obj;
}

PriorityWeights PriorityWeights::fromJson(const QJsonObject& obj) {
    PriorityWeights w;
    w.baseMultiplier = obj.value(QStringLiteral("baseMultiplier")).toInt(w.baseMultiplier);
    w.overdueBaseBoost = obj.value(QStringLiteral("overdueBaseBoost")).toInt(w.overdueBaseBoost);
    w.overduePerDayPenalty = obj.value(QStringLiteral("overduePerDayPenalty")).toInt(w.overduePerDayPenalty);
    w.maxOverduePenalty = obj.value(QStringLiteral("maxOverduePenalty")).toInt(w.maxOverduePenalty);
    w.dueTodayBoost = obj.value(QStringLiteral("dueTodayBoost")).toInt(w.dueTodayBoost);
    w.dueSoon3DaysBoost = obj.value(QStringLiteral("dueSoon3DaysBoost")).toInt(w.dueSoon3DaysBoost);
    w.dueWithin7DaysBoost = obj.value(QStringLiteral("dueWithin7DaysBoost")).toInt(w.dueWithin7DaysBoost);
    w.dueWithin14DaysBoost = obj.value(QStringLiteral("dueWithin14DaysBoost")).toInt(w.dueWithin14DaysBoost);
    w.enableQuickWinBonus = obj.value(QStringLiteral("enableQuickWinBonus")).toBool(w.enableQuickWinBonus);
    w.quickWinBonusPoints = obj.value(QStringLiteral("quickWinBonusPoints")).toInt(w.quickWinBonusPoints);
    return w;
}

PriorityEngine::PriorityEngine(const PriorityWeights& weights)
    : m_weights(weights) {}

QString PriorityEngine::tierDisplayName(UrgencyTier tier) {
    switch (tier) {
    case UrgencyTier::Overdue:
        return QStringLiteral("Overdue");
    case UrgencyTier::DueToday:
        return QStringLiteral("Due Today");
    case UrgencyTier::Approaching:
        return QStringLiteral("Due Soon (1-3d)");
    case UrgencyTier::DueSoon:
        return QStringLiteral("This Week (4-7d)");
    case UrgencyTier::Scheduled:
        return QStringLiteral("Scheduled");
    case UrgencyTier::Completed:
        return QStringLiteral("Completed");
    }
    return QStringLiteral("Scheduled");
}

PriorityBreakdown PriorityEngine::evaluate(const Task& task,
                                           const QDate& referenceDate) const {
    PriorityBreakdown b;
    const int clampedPriority = qBound(1, task.userPriority, 5);
    b.userPriorityPoints = clampedPriority * m_weights.baseMultiplier;

    if (task.completed) {
        b.tier = UrgencyTier::Completed;
        b.tierLabel = tierDisplayName(b.tier);
        b.daysUntilDue = task.dueDate.isValid() ? static_cast<int>(referenceDate.daysTo(task.dueDate)) : 0;
        b.totalScore = 0;
        b.explanation = QStringLiteral("Task completed — archived below active priorities.");
        return b;
    }

    if (!task.dueDate.isValid()) {
        b.tier = UrgencyTier::Scheduled;
        b.tierLabel = tierDisplayName(b.tier);
        b.daysUntilDue = 9999;
        b.totalScore = b.userPriorityPoints;
        b.explanation = QStringLiteral("Base %1 (%2 x %3) + 0 urgency (no due date)")
                            .arg(b.userPriorityPoints)
                            .arg(clampedPriority)
                            .arg(m_weights.baseMultiplier);
        return b;
    }

    const int days = static_cast<int>(referenceDate.daysTo(task.dueDate));
    b.daysUntilDue = days;

    QString urgencyReason;
    if (days < 0) {
        const int overdueDays = -days;
        b.tier = UrgencyTier::Overdue;
        b.urgencyBoost = m_weights.overdueBaseBoost;
        b.overduePenalty = qMin(overdueDays * m_weights.overduePerDayPenalty,
                                m_weights.maxOverduePenalty);
        urgencyReason = QStringLiteral("+%1 overdue boost +%2 (%3d late)")
                            .arg(b.urgencyBoost)
                            .arg(b.overduePenalty)
                            .arg(overdueDays);
    } else if (days == 0) {
        b.tier = UrgencyTier::DueToday;
        b.urgencyBoost = m_weights.dueTodayBoost;
        urgencyReason = QStringLiteral("+%1 due today").arg(b.urgencyBoost);
    } else if (days <= 3) {
        b.tier = UrgencyTier::Approaching;
        b.urgencyBoost = m_weights.dueSoon3DaysBoost;
        urgencyReason = QStringLiteral("+%1 due in %2d (within 3 days)")
                            .arg(b.urgencyBoost)
                            .arg(days);
    } else if (days <= 7) {
        b.tier = UrgencyTier::DueSoon;
        b.urgencyBoost = m_weights.dueWithin7DaysBoost;
        urgencyReason = QStringLiteral("+%1 due in %2d (within 7 days)")
                            .arg(b.urgencyBoost)
                            .arg(days);
    } else if (days <= 14) {
        b.tier = UrgencyTier::Scheduled;
        b.urgencyBoost = m_weights.dueWithin14DaysBoost;
        urgencyReason = QStringLiteral("+%1 due in %2d (within 14 days)")
                            .arg(b.urgencyBoost)
                            .arg(days);
    } else {
        b.tier = UrgencyTier::Scheduled;
        b.urgencyBoost = 0;
        urgencyReason = QStringLiteral("+0 scheduled (%1d away)").arg(days);
    }

    if (m_weights.enableQuickWinBonus && task.estimatedMinutes <= 30 && days <= 3) {
        b.quickWinBonus = m_weights.quickWinBonusPoints;
    }

    b.tierLabel = tierDisplayName(b.tier);
    b.totalScore = b.userPriorityPoints + b.urgencyBoost + b.overduePenalty + b.quickWinBonus;

    QString exp = QStringLiteral("Base %1 (%2 x %3) %4")
                      .arg(b.userPriorityPoints)
                      .arg(clampedPriority)
                      .arg(m_weights.baseMultiplier)
                      .arg(urgencyReason);
    if (b.quickWinBonus > 0) {
        exp += QStringLiteral(" +%1 quick-win (<=30m)").arg(b.quickWinBonus);
    }
    exp += QStringLiteral(" = %1").arg(b.totalScore);
    b.explanation = exp;
    return b;
}

void PriorityEngine::applyTo(Task& task, const QDate& referenceDate) const {
    task.priority = evaluate(task, referenceDate);
}

} // namespace sptm
