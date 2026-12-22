#pragma once

#include "TaskManager.h"
#include "Theme.h"
#include <QWidget>

namespace sptm {

class StatsChartWidget : public QWidget {
    Q_OBJECT

public:
    enum class ChartKind {
        CompletionDonut,
        CategoryBars,
        UrgencyDistribution,
        Upcoming7Days
    };

    explicit StatsChartWidget(ChartKind kind, QWidget* parent = nullptr);

    void setStats(const TaskStats& stats);
    void setThemeMode(ThemeMode mode);

protected:
    void paintEvent(QPaintEvent* event) override;
    QSize sizeHint() const override;

private:
    void drawDonut(QPainter& p, const QRect& area, const ThemePalette& pal);
    void drawCategoryBars(QPainter& p, const QRect& area, const ThemePalette& pal);
    void drawUrgencyBars(QPainter& p, const QRect& area, const ThemePalette& pal);
    void drawUpcoming7Days(QPainter& p, const QRect& area, const ThemePalette& pal);

    ChartKind m_kind;
    TaskStats m_stats;
    ThemeMode m_theme = ThemeMode::Light;
};

} // namespace sptm
