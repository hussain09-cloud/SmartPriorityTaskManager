#pragma once

#include "Task.h"
#include <QColor>
#include <QString>

namespace sptm {

enum class ThemeMode {
    Light = 0,
    Dark
};

struct ThemePalette {
    QColor bg;
    QColor sidebarBg;
    QColor surface;
    QColor surfaceAlt;
    QColor hover;
    QColor selected;
    QColor border;
    QColor textPrimary;
    QColor textSecondary;
    QColor textMuted;

    // Semantic accents (teal primary — crisp, calm, high-contrast)
    QColor accent;
    QColor accentHover;
    QColor accentSoft;
    QColor accentText;

    // Urgency colors
    QColor overdue;
    QColor overdueSoft;
    QColor dueToday;
    QColor dueTodaySoft;
    QColor approaching;
    QColor approachingSoft;
    QColor dueSoon;
    QColor dueSoonSoft;
    QColor scheduled;
    QColor scheduledSoft;
    QColor completed;
    QColor completedSoft;
};

class Theme {
public:
    static ThemePalette palette(ThemeMode mode);
    static QString styleSheet(ThemeMode mode);
    static QColor categoryColor(const QString& category, ThemeMode mode);
    static QColor tierColor(UrgencyTier tier, ThemeMode mode);
    static QColor tierSoftBg(UrgencyTier tier, ThemeMode mode);
};

} // namespace sptm
