#include "Theme.h"

namespace sptm {

ThemePalette Theme::palette(ThemeMode mode) {
    ThemePalette p;
    if (mode == ThemeMode::Dark) {
        p.bg              = QColor(QStringLiteral("#11161d"));
        p.sidebarBg       = QColor(QStringLiteral("#151c25"));
        p.surface         = QColor(QStringLiteral("#1b232e"));
        p.surfaceAlt      = QColor(QStringLiteral("#222c3a"));
        p.hover           = QColor(QStringLiteral("#253141"));
        p.selected        = QColor(QStringLiteral("#19383c"));
        p.border          = QColor(QStringLiteral("#2c3747"));
        p.textPrimary     = QColor(QStringLiteral("#f1f5f9"));
        p.textSecondary   = QColor(QStringLiteral("#cbd5e1"));
        p.textMuted       = QColor(QStringLiteral("#8899ae"));

        p.accent          = QColor(QStringLiteral("#14b8a6"));
        p.accentHover     = QColor(QStringLiteral("#2dd4bf"));
        p.accentSoft      = QColor(QStringLiteral("#133737"));
        p.accentText      = QColor(QStringLiteral("#042f2e"));

        p.overdue         = QColor(QStringLiteral("#fb7185"));
        p.overdueSoft     = QColor(QStringLiteral("#3c1a24"));
        p.dueToday        = QColor(QStringLiteral("#fbbf24"));
        p.dueTodaySoft    = QColor(QStringLiteral("#3a2b10"));
        p.approaching     = QColor(QStringLiteral("#38bdf8"));
        p.approachingSoft = QColor(QStringLiteral("#132e42"));
        p.dueSoon         = QColor(QStringLiteral("#2dd4bf"));
        p.dueSoonSoft     = QColor(QStringLiteral("#133436"));
        p.scheduled       = QColor(QStringLiteral("#94a3b8"));
        p.scheduledSoft   = QColor(QStringLiteral("#242f3e"));
        p.completed       = QColor(QStringLiteral("#4ade80"));
        p.completedSoft   = QColor(QStringLiteral("#143326"));
    } else {
        p.bg              = QColor(QStringLiteral("#f4f6f8"));
        p.sidebarBg       = QColor(QStringLiteral("#ffffff"));
        p.surface         = QColor(QStringLiteral("#ffffff"));
        p.surfaceAlt      = QColor(QStringLiteral("#f8fafc"));
        p.hover           = QColor(QStringLiteral("#f1f5f9"));
        p.selected        = QColor(QStringLiteral("#e6f6f4"));
        p.border          = QColor(QStringLiteral("#e2e8f0"));
        p.textPrimary     = QColor(QStringLiteral("#0f172a"));
        p.textSecondary   = QColor(QStringLiteral("#334155"));
        p.textMuted       = QColor(QStringLiteral("#64748b"));

        p.accent          = QColor(QStringLiteral("#0f766e"));
        p.accentHover     = QColor(QStringLiteral("#0d9488"));
        p.accentSoft      = QColor(QStringLiteral("#ccfbf1"));
        p.accentText      = QColor(QStringLiteral("#ffffff"));

        p.overdue         = QColor(QStringLiteral("#dc2626"));
        p.overdueSoft     = QColor(QStringLiteral("#fee2e2"));
        p.dueToday        = QColor(QStringLiteral("#d97706"));
        p.dueTodaySoft    = QColor(QStringLiteral("#fef3c7"));
        p.approaching     = QColor(QStringLiteral("#0284c7"));
        p.approachingSoft = QColor(QStringLiteral("#e0f2fe"));
        p.dueSoon         = QColor(QStringLiteral("#0f766e"));
        p.dueSoonSoft     = QColor(QStringLiteral("#ccfbf1"));
        p.scheduled       = QColor(QStringLiteral("#475569"));
        p.scheduledSoft   = QColor(QStringLiteral("#f1f5f9"));
        p.completed       = QColor(QStringLiteral("#16a34a"));
        p.completedSoft   = QColor(QStringLiteral("#dcfce7"));
    }
    return p;
}

QColor Theme::tierColor(UrgencyTier tier, ThemeMode mode) {
    const ThemePalette p = palette(mode);
    switch (tier) {
    case UrgencyTier::Overdue:     return p.overdue;
    case UrgencyTier::DueToday:    return p.dueToday;
    case UrgencyTier::Approaching: return p.approaching;
    case UrgencyTier::DueSoon:     return p.dueSoon;
    case UrgencyTier::Scheduled:   return p.scheduled;
    case UrgencyTier::Completed:   return p.completed;
    }
    return p.scheduled;
}

QColor Theme::tierSoftBg(UrgencyTier tier, ThemeMode mode) {
    const ThemePalette p = palette(mode);
    switch (tier) {
    case UrgencyTier::Overdue:     return p.overdueSoft;
    case UrgencyTier::DueToday:    return p.dueTodaySoft;
    case UrgencyTier::Approaching: return p.approachingSoft;
    case UrgencyTier::DueSoon:     return p.dueSoonSoft;
    case UrgencyTier::Scheduled:   return p.scheduledSoft;
    case UrgencyTier::Completed:   return p.completedSoft;
    }
    return p.scheduledSoft;
}

QColor Theme::categoryColor(const QString& category, ThemeMode mode) {
    const QString key = category.toLower();
    const bool dark = (mode == ThemeMode::Dark);
    if (key == QStringLiteral("assignment")) return QColor(dark ? "#fb7185" : "#e11d48");
    if (key == QStringLiteral("project"))    return QColor(dark ? "#2dd4bf" : "#0f766e");
    if (key == QStringLiteral("study"))      return QColor(dark ? "#38bdf8" : "#0284c7");
    if (key == QStringLiteral("work"))       return QColor(dark ? "#fbbf24" : "#b45309");
    if (key == QStringLiteral("health"))     return QColor(dark ? "#4ade80" : "#15803d");
    if (key == QStringLiteral("personal"))   return QColor(dark ? "#a78bfa" : "#6d28d9");
    return QColor(dark ? "#94a3b8" : "#475569");
}

QString Theme::styleSheet(ThemeMode mode) {
    const ThemePalette p = palette(mode);
    return QStringLiteral(R"(
        QWidget {
            font-family: "Liberation Sans", "DejaVu Sans", "Segoe UI", "Inter", sans-serif;
            font-size: 13px;
            color: %1;
            background-color: transparent;
        }
        QMainWindow, QDialog {
            background-color: %2;
        }
        #Sidebar {
            background-color: %3;
            border-right: 1px solid %4;
        }
        #TopBar {
            background-color: %5;
            border-bottom: 1px solid %4;
        }
        #BrandTitle {
            font-size: 16px;
            font-weight: 700;
            color: %1;
        }
        #BrandSubtitle {
            font-size: 11px;
            color: %6;
        }
        #SectionHeading {
            font-size: 11px;
            font-weight: 700;
            color: %6;
            padding: 8px 10px 4px 10px;
        }
        #Card, #KpiCard, #InspectorPanel, #FocusCard, #BoardColumn {
            background-color: %5;
            border: 1px solid %4;
            border-radius: 10px;
        }
        #FocusCard {
            background-color: %13;
            border: 1px solid %4;
        }
        #BoardCard {
            background-color: %7;
            border: 1px solid %4;
            border-radius: 8px;
        }
        #BoardCard:hover {
            background-color: %8;
        }
        #NavButton {
            text-align: left;
            padding: 8px 12px;
            border-radius: 8px;
            border: none;
            font-size: 13px;
            color: %9;
            background-color: transparent;
        }
        #NavButton:hover {
            background-color: %8;
            color: %1;
        }
        #NavButton:checked {
            background-color: %10;
            color: %11;
            font-weight: 700;
        }
        QPushButton {
            background-color: %5;
            border: 1px solid %4;
            border-radius: 7px;
            padding: 6px 12px;
            color: %1;
            font-weight: 500;
        }
        QPushButton:hover {
            background-color: %8;
        }
        QPushButton:disabled {
            color: %6;
            background-color: %7;
        }
        QPushButton::menu-indicator {
            image: none;
            width: 0px;
        }
        QPushButton#PrimaryButton {
            background-color: %11;
            border: 1px solid %11;
            color: %12;
            font-weight: 700;
            padding: 7px 15px;
        }
        QPushButton#PrimaryButton:hover {
            background-color: %14;
            border-color: %14;
        }
        QPushButton#DangerButton {
            color: %15;
            border-color: %4;
            background-color: %5;
        }
        QPushButton#DangerButton:hover {
            background-color: %16;
            border-color: %15;
        }
        QPushButton#SegButton {
            border-radius: 6px;
            padding: 5px 12px;
            border: 1px solid transparent;
            background-color: transparent;
            color: %9;
            font-weight: 600;
        }
        QPushButton#SegButton:hover {
            background-color: %8;
            color: %1;
        }
        QPushButton#SegButton:checked {
            background-color: %5;
            border: 1px solid %4;
            color: %11;
        }
        QLineEdit, QTextEdit, QPlainTextEdit, QComboBox, QDateEdit, QSpinBox {
            background-color: %7;
            border: 1px solid %4;
            border-radius: 7px;
            padding: 6px 10px;
            color: %1;
            selection-background-color: %11;
            selection-color: %12;
        }
        QLineEdit:focus, QTextEdit:focus, QPlainTextEdit:focus, QComboBox:focus, QDateEdit:focus, QSpinBox:focus {
            border: 1px solid %11;
            background-color: %5;
        }
        QComboBox::drop-down {
            border: none;
            width: 24px;
        }
        QComboBox QAbstractItemView {
            background-color: %5;
            border: 1px solid %4;
            color: %1;
            selection-background-color: %10;
            selection-color: %1;
            padding: 4px;
        }
        QTableView {
            background-color: %5;
            alternate-background-color: %7;
            border: 1px solid %4;
            border-radius: 10px;
            gridline-color: transparent;
            selection-background-color: %10;
            selection-color: %1;
            outline: none;
        }
        QTableView::item {
            padding: 6px 8px;
            border-bottom: 1px solid %4;
        }
        QHeaderView::section {
            background-color: %7;
            color: %6;
            font-size: 11px;
            font-weight: 700;
            text-transform: uppercase;
            padding: 8px 10px;
            border: none;
            border-bottom: 1px solid %4;
        }
        QScrollArea {
            border: none;
            background-color: transparent;
        }
        QScrollBar:vertical {
            background: transparent;
            width: 8px;
            margin: 2px;
        }
        QScrollBar::handle:vertical {
            background: %4;
            border-radius: 4px;
            min-height: 24px;
        }
        QScrollBar::handle:vertical:hover {
            background: %6;
        }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical {
            height: 0px;
        }
        QScrollBar:horizontal {
            background: transparent;
            height: 8px;
            margin: 2px;
        }
        QScrollBar::handle:horizontal {
            background: %4;
            border-radius: 4px;
            min-width: 24px;
        }
        QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal {
            width: 0px;
        }
        QStatusBar {
            background-color: %5;
            border-top: 1px solid %4;
            color: %6;
            font-size: 12px;
            padding: 2px 8px;
        }
        QTabWidget::pane {
            border: 1px solid %4;
            border-radius: 8px;
            background-color: %5;
            padding: 6px;
        }
        QTabBar::tab {
            background: transparent;
            color: %9;
            padding: 7px 14px;
            border-bottom: 2px solid transparent;
            font-weight: 600;
        }
        QTabBar::tab:selected {
            color: %11;
            border-bottom: 2px solid %11;
        }
        QToolTip {
            background-color: %5;
            color: %1;
            border: 1px solid %4;
            padding: 5px 8px;
            border-radius: 6px;
        }
        QMenu {
            background-color: %5;
            border: 1px solid %4;
            border-radius: 8px;
            padding: 4px;
        }
        QMenu::item {
            padding: 6px 18px;
            border-radius: 5px;
        }
        QMenu::item:selected {
            background-color: %10;
            color: %1;
        }
    )")
        .arg(p.textPrimary.name())      // %1
        .arg(p.bg.name())               // %2
        .arg(p.sidebarBg.name())        // %3
        .arg(p.border.name())           // %4
        .arg(p.surface.name())          // %5
        .arg(p.textMuted.name())        // %6
        .arg(p.surfaceAlt.name())       // %7
        .arg(p.hover.name())            // %8
        .arg(p.textSecondary.name())    // %9
        .arg(p.selected.name())         // %10
        .arg(p.accent.name())           // %11
        .arg(p.accentText.name())       // %12
        .arg(p.accentSoft.name())       // %13
        .arg(p.accentHover.name())      // %14
        .arg(p.overdue.name())          // %15
        .arg(p.overdueSoft.name());     // %16
}

} // namespace sptm
