#include "TaskDelegates.h"
#include "TaskTableModel.h"

#include <QPainter>
#include <QPainterPath>

namespace sptm {

TaskItemDelegate::TaskItemDelegate(QObject* parent)
    : QStyledItemDelegate(parent) {}

QSize TaskItemDelegate::sizeHint(const QStyleOptionViewItem& option,
                                 const QModelIndex& index) const {
    Q_UNUSED(option);
    Q_UNUSED(index);
    return QSize(100, 52);
}

void TaskItemDelegate::paint(QPainter* painter,
                             const QStyleOptionViewItem& option,
                             const QModelIndex& index) const {
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);

    const ThemePalette p = Theme::palette(m_theme);
    const bool selected = (option.state & QStyle::State_Selected);
    const bool hovered = (option.state & QStyle::State_MouseOver);
    const bool completed = index.data(TaskTableModel::CompletedRole).toBool();
    const UrgencyTier tier = static_cast<UrgencyTier>(index.data(TaskTableModel::TierRole).toInt());

    // Row background
    if (selected) {
        painter->fillRect(option.rect, p.selected);
    } else if (hovered) {
        painter->fillRect(option.rect, p.hover);
    } else if (index.row() % 2 == 1) {
        painter->fillRect(option.rect, p.surfaceAlt);
    } else {
        painter->fillRect(option.rect, p.surface);
    }

    // Subtle bottom divider
    painter->setPen(p.border);
    painter->drawLine(option.rect.bottomLeft(), option.rect.bottomRight());

    const QRect r = option.rect;

    switch (index.column()) {
    case TaskTableModel::ColDone: {
        // Custom crisp circular checkbox
        const int sz = 18;
        const QRect box(r.center().x() - sz / 2, r.center().y() - sz / 2, sz, sz);
        if (completed) {
            painter->setPen(Qt::NoPen);
            painter->setBrush(p.completed);
            painter->drawEllipse(box);
            painter->setPen(QPen(Qt::white, 2.2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            QPainterPath check;
            check.moveTo(box.left() + 4.5, box.center().y() + 0.5);
            check.lineTo(box.center().x() - 1.0, box.bottom() - 5.0);
            check.lineTo(box.right() - 4.0, box.top() + 5.5);
            painter->drawPath(check);
        } else {
            const QColor ringColor = (tier == UrgencyTier::Overdue) ? p.overdue : p.textMuted;
            painter->setPen(QPen(ringColor, 1.8));
            painter->setBrush(Qt::NoBrush);
            painter->drawEllipse(box);
        }
        break;
    }

    case TaskTableModel::ColSmartScore: {
        const int score = index.data(TaskTableModel::SmartScoreRole).toInt();
        const QColor fg = Theme::tierColor(tier, m_theme);
        const QColor bg = Theme::tierSoftBg(tier, m_theme);
        const QString text = completed ? QStringLiteral("DONE") : QString::number(score);

        const int pw = completed ? 54 : 52;
        const int ph = 26;
        const QRect pill(r.center().x() - pw / 2, r.center().y() - ph / 2, pw, ph);
        painter->setPen(Qt::NoPen);
        painter->setBrush(bg);
        painter->drawRoundedRect(pill, 13, 13);

        QFont f = option.font;
        f.setPointSize(completed ? 8 : 10);
        f.setBold(true);
        painter->setFont(f);
        painter->setPen(fg);
        painter->drawText(pill, Qt::AlignCenter, text);
        break;
    }

    case TaskTableModel::ColTitle: {
        const QString title = index.data(Qt::DisplayRole).toString();
        const QStringList tags = index.data(TaskTableModel::TagsRole).toStringList();
        const QString notes = index.data(TaskTableModel::NotesRole).toString().trimmed();
        const QString recLabel = index.data(TaskTableModel::RecurrenceRole).toString();

        QFont titleFont = option.font;
        titleFont.setPointSize(10);
        titleFont.setBold(!completed);
        titleFont.setStrikeOut(completed);
        painter->setFont(titleFont);
        painter->setPen(completed ? p.textMuted : p.textPrimary);

        const bool hasSubtitle = !tags.isEmpty() || !notes.isEmpty() || !recLabel.isEmpty();
        QRect titleRect = r.adjusted(10, hasSubtitle ? 7 : 0, -10, hasSubtitle ? -22 : 0);
        const QString elidedTitle = painter->fontMetrics().elidedText(title, Qt::ElideRight, titleRect.width());
        painter->drawText(titleRect, Qt::AlignVCenter | Qt::AlignLeft, elidedTitle);

        if (hasSubtitle) {
            QString sub;
            if (!recLabel.isEmpty()) {
                sub = QStringLiteral("↻ ") + recLabel;
            }
            if (!tags.isEmpty()) {
                QStringList hashTags;
                for (int i = 0; i < qMin(3, tags.size()); ++i) {
                    hashTags.append(QStringLiteral("#") + tags[i]);
                }
                if (!sub.isEmpty()) sub += QStringLiteral("  ·  ");
                sub += hashTags.join(QStringLiteral("  "));
            }
            if (!notes.isEmpty()) {
                if (!sub.isEmpty()) sub += QStringLiteral("  ·  ");
                sub += notes;
            }
            QFont subFont = option.font;
            subFont.setPointSize(8);
            painter->setFont(subFont);
            painter->setPen(p.textMuted);
            QRect subRect = r.adjusted(10, 27, -10, -5);
            const QString elidedSub = painter->fontMetrics().elidedText(sub, Qt::ElideRight, subRect.width());
            painter->drawText(subRect, Qt::AlignVCenter | Qt::AlignLeft, elidedSub);
        }
        break;
    }

    case TaskTableModel::ColCategory: {
        const QString cat = index.data(Qt::DisplayRole).toString();
        const QColor c = Theme::categoryColor(cat, m_theme);
        QColor soft = c;
        soft.setAlpha(m_theme == ThemeMode::Dark ? 45 : 26);

        QFont f = option.font;
        f.setPointSize(8);
        f.setBold(true);
        painter->setFont(f);
        const int tw = painter->fontMetrics().horizontalAdvance(cat);
        const int pw = qMin(r.width() - 10, tw + 20);
        const int ph = 24;
        const QRect pill(r.center().x() - pw / 2, r.center().y() - ph / 2, pw, ph);
        painter->setPen(Qt::NoPen);
        painter->setBrush(soft);
        painter->drawRoundedRect(pill, 6, 6);
        painter->setPen(c);
        painter->drawText(pill, Qt::AlignCenter, cat);
        break;
    }

    case TaskTableModel::ColUserPriority: {
        const int prio = index.data(TaskTableModel::UserPriorityRole).toInt();
        // Draw 5 sleek dot indicators + P# label
        const int totalDotsW = 5 * 8 + 4 * 3;
        const int startX = r.center().x() - totalDotsW / 2;
        const int cy = r.center().y() - 6;
        QColor activeColor = p.accent;
        if (prio >= 5) activeColor = p.overdue;
        else if (prio == 4) activeColor = p.dueToday;
        else if (prio == 3) activeColor = p.approaching;
        else activeColor = p.scheduled;

        for (int i = 0; i < 5; ++i) {
            painter->setPen(Qt::NoPen);
            painter->setBrush(i < prio && !completed ? activeColor : p.border);
            painter->drawEllipse(startX + i * 11, cy, 7, 7);
        }

        QFont f = option.font;
        f.setPointSize(8);
        painter->setFont(f);
        painter->setPen(p.textMuted);
        painter->drawText(QRect(r.left(), cy + 9, r.width(), 14), Qt::AlignCenter,
                          QStringLiteral("P%1/5").arg(prio));
        break;
    }

    case TaskTableModel::ColDueDate: {
        const QString due = index.data(TaskTableModel::DueLabelRole).toString();
        const QColor fg = completed ? p.textMuted : Theme::tierColor(tier, m_theme);
        QFont f = option.font;
        f.setPointSize(9);
        f.setBold(!completed && (tier == UrgencyTier::Overdue || tier == UrgencyTier::DueToday));
        painter->setFont(f);
        painter->setPen(fg);
        painter->drawText(r.adjusted(6, 0, -6, 0), Qt::AlignCenter, due);
        break;
    }

    case TaskTableModel::ColEstimate: {
        const QString est = index.data(Qt::DisplayRole).toString();
        QFont f = option.font;
        f.setPointSize(9);
        painter->setFont(f);
        painter->setPen(p.textMuted);
        painter->drawText(r.adjusted(4, 0, -4, 0), Qt::AlignCenter, est);
        break;
    }

    default:
        QStyledItemDelegate::paint(painter, option, index);
        break;
    }

    painter->restore();
}

} // namespace sptm
