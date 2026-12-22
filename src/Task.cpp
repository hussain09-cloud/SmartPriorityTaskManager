#include "Task.h"

#include <QJsonArray>
#include <QUuid>

namespace sptm {

QString Task::generateId() {
    return QUuid::createUuid().toString(QUuid::WithoutBraces);
}

QStringList Task::defaultCategories() {
    return {
        QStringLiteral("Study"),
        QStringLiteral("Project"),
        QStringLiteral("Assignment"),
        QStringLiteral("Work"),
        QStringLiteral("Personal"),
        QStringLiteral("Health")
    };
}

QString Task::tagsJoined() const {
    return tags.join(QStringLiteral(", "));
}

QString Task::dueLabel(const QDate& referenceDate) const {
    if (!dueDate.isValid()) {
        return QStringLiteral("No due date");
    }
    if (completed) {
        return dueDate.toString(QStringLiteral("MMM d, yyyy"));
    }
    const qint64 days = referenceDate.daysTo(dueDate);
    if (days < -1) {
        return QStringLiteral("%1 days overdue").arg(-days);
    }
    if (days == -1) {
        return QStringLiteral("Yesterday");
    }
    if (days == 0) {
        return QStringLiteral("Today");
    }
    if (days == 1) {
        return QStringLiteral("Tomorrow");
    }
    if (days <= 7) {
        return QStringLiteral("In %1 days").arg(days);
    }
    return dueDate.toString(QStringLiteral("MMM d, yyyy"));
}

QString Task::recurrenceToKey(Recurrence r) {
    switch (r) {
    case Recurrence::Daily:   return QStringLiteral("daily");
    case Recurrence::Weekly:  return QStringLiteral("weekly");
    case Recurrence::Monthly: return QStringLiteral("monthly");
    case Recurrence::None:
    default:                  return QStringLiteral("none");
    }
}

Recurrence Task::recurrenceFromKey(const QString& key) {
    const QString k = key.trimmed().toLower();
    if (k == QStringLiteral("daily"))   return Recurrence::Daily;
    if (k == QStringLiteral("weekly"))  return Recurrence::Weekly;
    if (k == QStringLiteral("monthly")) return Recurrence::Monthly;
    return Recurrence::None;
}

QString Task::recurrenceLabel() const {
    switch (recurrence) {
    case Recurrence::Daily:   return QStringLiteral("Daily");
    case Recurrence::Weekly:  return QStringLiteral("Weekly");
    case Recurrence::Monthly: return QStringLiteral("Monthly");
    case Recurrence::None:
    default:                  return QString();
    }
}

QDate Task::nextOccurrenceDate(const QDate& referenceDate) const {
    const QDate base = (dueDate.isValid() && dueDate >= referenceDate) ? dueDate : referenceDate;
    switch (recurrence) {
    case Recurrence::Daily:   return base.addDays(1);
    case Recurrence::Weekly:  return base.addDays(7);
    case Recurrence::Monthly: return base.addMonths(1);
    case Recurrence::None:
    default:                  return QDate();
    }
}

QJsonObject Task::toJson() const {
    QJsonObject obj;
    obj.insert(QStringLiteral("id"), id);
    obj.insert(QStringLiteral("title"), title);
    obj.insert(QStringLiteral("notes"), notes);
    obj.insert(QStringLiteral("category"), category);

    QJsonArray tagsArr;
    for (const QString& tag : tags) {
        const QString trimmed = tag.trimmed();
        if (!trimmed.isEmpty()) {
            tagsArr.append(trimmed);
        }
    }
    obj.insert(QStringLiteral("tags"), tagsArr);

    obj.insert(QStringLiteral("userPriority"), qBound(1, userPriority, 5));
    obj.insert(QStringLiteral("dueDate"), dueDate.isValid() ? dueDate.toString(Qt::ISODate) : QString());
    obj.insert(QStringLiteral("completed"), completed);
    obj.insert(QStringLiteral("estimatedMinutes"), qMax(5, estimatedMinutes));
    obj.insert(QStringLiteral("recurrence"), recurrenceToKey(recurrence));
    obj.insert(QStringLiteral("createdAt"),
               createdAt.isValid() ? createdAt.toString(Qt::ISODate)
                                   : QDateTime::currentDateTime().toString(Qt::ISODate));
    obj.insert(QStringLiteral("completedAt"),
               completedAt.isValid() ? completedAt.toString(Qt::ISODate) : QString());
    obj.insert(QStringLiteral("smartScore"), priority.totalScore);
    return obj;
}

Task Task::fromJson(const QJsonObject& obj) {
    Task t;
    t.id = obj.value(QStringLiteral("id")).toString();
    if (t.id.isEmpty()) {
        t.id = generateId();
    }

    // Support both "title" and legacy "description" field names cleanly
    t.title = obj.value(QStringLiteral("title")).toString();
    if (t.title.isEmpty()) {
        t.title = obj.value(QStringLiteral("description")).toString();
    }
    t.notes = obj.value(QStringLiteral("notes")).toString();
    t.category = obj.value(QStringLiteral("category")).toString(QStringLiteral("Study"));
    if (t.category.trimmed().isEmpty()) {
        t.category = QStringLiteral("Study");
    }

    const QJsonArray tagsArr = obj.value(QStringLiteral("tags")).toArray();
    for (const QJsonValue& v : tagsArr) {
        const QString tag = v.toString().trimmed();
        if (!tag.isEmpty()) {
            t.tags.append(tag);
        }
    }

    t.userPriority = qBound(1, obj.value(QStringLiteral("userPriority")).toInt(3), 5);
    const QString dueStr = obj.value(QStringLiteral("dueDate")).toString();
    if (!dueStr.isEmpty()) {
        t.dueDate = QDate::fromString(dueStr, Qt::ISODate);
    }

    t.completed = obj.value(QStringLiteral("completed")).toBool(false);
    t.estimatedMinutes = qMax(5, obj.value(QStringLiteral("estimatedMinutes")).toInt(45));
    t.recurrence = recurrenceFromKey(obj.value(QStringLiteral("recurrence")).toString());

    const QString createdStr = obj.value(QStringLiteral("createdAt")).toString();
    t.createdAt = createdStr.isEmpty() ? QDateTime::currentDateTime()
                                       : QDateTime::fromString(createdStr, Qt::ISODate);
    if (!t.createdAt.isValid()) {
        t.createdAt = QDateTime::currentDateTime();
    }

    const QString completedStr = obj.value(QStringLiteral("completedAt")).toString();
    if (!completedStr.isEmpty()) {
        t.completedAt = QDateTime::fromString(completedStr, Qt::ISODate);
    }
    return t;
}

} // namespace sptm
