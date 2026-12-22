#pragma once

#include "Task.h"
#include <QDate>
#include <QJsonObject>

namespace sptm {

/**
 * Configurable weights for the rule-based Smart Priority Scoring Algorithm.
 *
 * Formula (matches Proposal Section 5.2):
 *   SmartScore = (userPriority * baseMultiplier)
 *              + urgencyBoost(daysUntilDue)
 *              + overduePenalty(daysOverdue)
 *              + quickWinBonus(estimatedMinutes)
 *
 * Completed tasks always return a score of 0 so active tasks stay at the top.
 */
struct PriorityWeights {
    int baseMultiplier = 10;         // 1..5 -> 10..50 base points
    int overdueBaseBoost = 40;       // Base urgency boost when overdue
    int overduePerDayPenalty = 3;    // Extra points per overdue day
    int maxOverduePenalty = 30;      // Cap so very old tasks stay bounded
    int dueTodayBoost = 32;          // Due today (0 days)
    int dueSoon3DaysBoost = 20;      // Due within 1-3 days
    int dueWithin7DaysBoost = 10;    // Due within 4-7 days
    int dueWithin14DaysBoost = 4;    // Due within 8-14 days
    bool enableQuickWinBonus = true; // +5 for tasks <= 30 min due within 3 days
    int quickWinBonusPoints = 5;

    QJsonObject toJson() const;
    static PriorityWeights fromJson(const QJsonObject& obj);
};

class PriorityEngine {
public:
    PriorityEngine() = default;
    explicit PriorityEngine(const PriorityWeights& weights);

    PriorityWeights weights() const { return m_weights; }
    void setWeights(const PriorityWeights& weights) { m_weights = weights; }

    PriorityBreakdown evaluate(const Task& task,
                               const QDate& referenceDate = QDate::currentDate()) const;

    void applyTo(Task& task,
                 const QDate& referenceDate = QDate::currentDate()) const;

    static QString tierDisplayName(UrgencyTier tier);

private:
    PriorityWeights m_weights;
};

} // namespace sptm
