#include "StatsChartWidget.h"

#include <QPainter>
#include <algorithm>

namespace sptm {

StatsChartWidget::StatsChartWidget(ChartKind kind, QWidget* parent)
    : QWidget(parent), m_kind(kind) {
    setMinimumHeight(220);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
}

void StatsChartWidget::setStats(const TaskStats& stats) {
    m_stats = stats;
    update();
}

void StatsChartWidget::setThemeMode(ThemeMode mode) {
    m_theme = mode;
    update();
}

QSize StatsChartWidget::sizeHint() const {
    return QSize(360, 230);
}

void StatsChartWidget::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    const ThemePalette pal = Theme::palette(m_theme);
    const QRect area = rect().adjusted(16, 12, -16, -12);

    switch (m_kind) {
    case ChartKind::CompletionDonut:     drawDonut(p, area, pal); break;
    case ChartKind::CategoryBars:        drawCategoryBars(p, area, pal); break;
    case ChartKind::UrgencyDistribution: drawUrgencyBars(p, area, pal); break;
    case ChartKind::Upcoming7Days:       drawUpcoming7Days(p, area, pal); break;
    }
}

void StatsChartWidget::drawDonut(QPainter& p, const QRect& area, const ThemePalette& pal) {
    const int d = qMin(area.width() / 2, area.height() - 16);
    const int diameter = qMax(100, qMin(d, 170));
    const QRect ring(area.left() + 8, area.center().y() - diameter / 2, diameter, diameter);
    const int thickness = 22;

    const QRectF arcRect = ring.adjusted(thickness / 2, thickness / 2, -thickness / 2, -thickness / 2);

    // Track
    p.setPen(QPen(pal.border, thickness, Qt::SolidLine, Qt::FlatCap));
    p.setBrush(Qt::NoBrush);
    p.drawArc(arcRect, 0, 360 * 16);

    const int total = qMax(1, m_stats.total);
    struct Slice { int count; QColor color; QString label; };
    const QVector<Slice> slices = {
        {m_stats.completed, pal.completed, QStringLiteral("Completed")},
        {m_stats.overdue, pal.overdue, QStringLiteral("Overdue")},
        {m_stats.dueToday, pal.dueToday, QStringLiteral("Due Today")},
        {qMax(0, m_stats.pending - m_stats.overdue - m_stats.dueToday), pal.approaching, QStringLiteral("Upcoming / Later")}
    };

    int startAngle = 90 * 16;
    for (const Slice& s : slices) {
        if (s.count <= 0) continue;
        const int span = -qRound((static_cast<double>(s.count) / total) * 360.0 * 16.0);
        p.setPen(QPen(s.color, thickness, Qt::SolidLine, Qt::FlatCap));
        p.drawArc(arcRect, startAngle, span);
        startAngle += span;
    }

    // Center percentage
    QFont big = font();
    big.setPointSize(20);
    big.setBold(true);
    p.setFont(big);
    p.setPen(pal.textPrimary);
    p.drawText(ring.adjusted(0, -14, 0, 0), Qt::AlignCenter,
               QStringLiteral("%1%").arg(qRound(m_stats.completionRate)));

    QFont small = font();
    small.setPointSize(8);
    p.setFont(small);
    p.setPen(pal.textMuted);
    p.drawText(ring.adjusted(0, 26, 0, 0), Qt::AlignCenter, QStringLiteral("Complete"));

    // Legend
    int lx = ring.right() + 28;
    int ly = area.center().y() - 52;
    for (const Slice& s : slices) {
        p.setPen(Qt::NoPen);
        p.setBrush(s.color);
        p.drawRoundedRect(lx, ly + 4, 12, 12, 3, 3);

        QFont lf = font();
        lf.setPointSize(10);
        p.setFont(lf);
        p.setPen(pal.textSecondary);
        p.drawText(lx + 20, ly, 160, 20, Qt::AlignVCenter | Qt::AlignLeft, s.label);

        lf.setBold(true);
        p.setFont(lf);
        p.setPen(pal.textPrimary);
        p.drawText(QRect(lx + 120, ly, area.right() - (lx + 120), 20),
                   Qt::AlignVCenter | Qt::AlignRight, QString::number(s.count));
        ly += 28;
    }
}

void StatsChartWidget::drawCategoryBars(QPainter& p, const QRect& area, const ThemePalette& pal) {
    if (m_stats.byCategory.isEmpty()) {
        p.setPen(pal.textMuted);
        p.drawText(area, Qt::AlignCenter, QStringLiteral("No tasks yet"));
        return;
    }

    QVector<QPair<QString, int>> items;
    int maxVal = 1;
    for (auto it = m_stats.byCategory.constBegin(); it != m_stats.byCategory.constEnd(); ++it) {
        items.append(qMakePair(it.key(), it.value()));
        maxVal = qMax(maxVal, it.value());
    }
    std::sort(items.begin(), items.end(), [](const auto& a, const auto& b) {
        return a.second > b.second;
    });

    const int count = qMin(6, items.size());
    const int rowH = qMax(24, area.height() / qMax(1, count));
    const int labelW = 92;
    const int valW = 36;
    const int barMaxW = qMax(40, area.width() - labelW - valW - 14);

    for (int i = 0; i < count; ++i) {
        const int y = area.top() + i * rowH + (rowH - 18) / 2;
        const QString& cat = items[i].first;
        const int val = items[i].second;
        const int pending = m_stats.pendingByCategory.value(cat, 0);

        QFont lf = font();
        lf.setPointSize(9);
        lf.setBold(true);
        p.setFont(lf);
        p.setPen(pal.textSecondary);
        p.drawText(QRect(area.left(), y - 2, labelW - 6, 22),
                   Qt::AlignVCenter | Qt::AlignRight, cat);

        const QRect track(area.left() + labelW, y + 2, barMaxW, 14);
        p.setPen(Qt::NoPen);
        p.setBrush(pal.surfaceAlt);
        p.drawRoundedRect(track, 7, 7);

        const int fillW = qMax(8, qRound((static_cast<double>(val) / maxVal) * barMaxW));
        QColor catCol = Theme::categoryColor(cat, m_theme);
        p.setBrush(catCol);
        p.drawRoundedRect(QRect(track.left(), track.top(), fillW, 14), 7, 7);

        QFont vf = font();
        vf.setPointSize(9);
        p.setFont(vf);
        p.setPen(pal.textMuted);
        p.drawText(QRect(track.right() + 8, y - 2, valW, 22),
                   Qt::AlignVCenter | Qt::AlignLeft,
                   QStringLiteral("%1/%2").arg(pending).arg(val));
    }
}

void StatsChartWidget::drawUrgencyBars(QPainter& p, const QRect& area, const ThemePalette& pal) {
    struct Row { UrgencyTier tier; QString label; };
    const QVector<Row> rows = {
        {UrgencyTier::Overdue,     QStringLiteral("Overdue")},
        {UrgencyTier::DueToday,    QStringLiteral("Due Today")},
        {UrgencyTier::Approaching, QStringLiteral("1-3 Days")},
        {UrgencyTier::DueSoon,     QStringLiteral("4-7 Days")},
        {UrgencyTier::Scheduled,   QStringLiteral("Scheduled")},
        {UrgencyTier::Completed,   QStringLiteral("Completed")}
    };

    int maxVal = 1;
    for (const auto& r : rows) {
        maxVal = qMax(maxVal, m_stats.byTier.value(static_cast<int>(r.tier), 0));
    }

    const int n = rows.size();
    const int colGap = 12;
    const int colW = qMax(24, (area.width() - (n - 1) * colGap) / n);
    const int bottomY = area.bottom() - 28;
    const int maxBarH = qMax(40, area.height() - 56);

    for (int i = 0; i < n; ++i) {
        const int val = m_stats.byTier.value(static_cast<int>(rows[i].tier), 0);
        const int x = area.left() + i * (colW + colGap);
        const int h = val > 0 ? qMax(10, qRound((static_cast<double>(val) / maxVal) * maxBarH)) : 4;
        const QColor c = Theme::tierColor(rows[i].tier, m_theme);

        p.setPen(Qt::NoPen);
        p.setBrush(val > 0 ? c : pal.border);
        p.drawRoundedRect(QRect(x + 4, bottomY - h, colW - 8, h), 6, 6);

        QFont vf = font();
        vf.setPointSize(9);
        vf.setBold(true);
        p.setFont(vf);
        p.setPen(pal.textPrimary);
        p.drawText(QRect(x, bottomY - h - 20, colW, 18), Qt::AlignCenter, QString::number(val));

        QFont lf = font();
        lf.setPointSize(8);
        p.setFont(lf);
        p.setPen(pal.textMuted);
        p.drawText(QRect(x - 6, bottomY + 6, colW + 12, 20), Qt::AlignCenter, rows[i].label);
    }
}

void StatsChartWidget::drawUpcoming7Days(QPainter& p, const QRect& area, const ThemePalette& pal) {
    const auto& days = m_stats.upcoming7Days;
    if (days.isEmpty()) {
        return;
    }

    int maxVal = 1;
    for (const auto& pair : days) {
        maxVal = qMax(maxVal, pair.second);
    }

    const int n = days.size();
    const int colGap = 10;
    const int colW = qMax(24, (area.width() - (n - 1) * colGap) / n);
    const int bottomY = area.bottom() - 30;
    const int maxBarH = qMax(40, area.height() - 58);

    // Baseline
    p.setPen(pal.border);
    p.drawLine(area.left(), bottomY, area.right(), bottomY);

    for (int i = 0; i < n; ++i) {
        const QDate& d = days[i].first;
        const int val = days[i].second;
        const int x = area.left() + i * (colW + colGap);
        const int h = val > 0 ? qMax(12, qRound((static_cast<double>(val) / maxVal) * maxBarH)) : 4;
        const QColor barColor = (i == 0) ? pal.dueToday : (i <= 3 ? pal.accent : pal.approaching);

        p.setPen(Qt::NoPen);
        p.setBrush(val > 0 ? barColor : pal.border);
        p.drawRoundedRect(QRect(x + 6, bottomY - h, colW - 12, h), 6, 6);

        QFont vf = font();
        vf.setPointSize(9);
        vf.setBold(true);
        p.setFont(vf);
        p.setPen(val > 0 ? pal.textPrimary : pal.textMuted);
        p.drawText(QRect(x, bottomY - h - 20, colW, 18), Qt::AlignCenter, QString::number(val));

        QFont lf = font();
        lf.setPointSize(8);
        lf.setBold(i == 0);
        p.setFont(lf);
        p.setPen(i == 0 ? pal.textPrimary : pal.textMuted);
        const QString lbl = (i == 0) ? QStringLiteral("Today") : d.toString(QStringLiteral("ddd"));
        p.drawText(QRect(x, bottomY + 6, colW, 18), Qt::AlignCenter, lbl);
    }
}

} // namespace sptm
