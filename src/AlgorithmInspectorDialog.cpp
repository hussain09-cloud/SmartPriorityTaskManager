#include "AlgorithmInspectorDialog.h"

#include <QCheckBox>
#include <QFormLayout>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSpinBox>
#include <QTabWidget>
#include <QTextBrowser>
#include <QVBoxLayout>

namespace sptm {

AlgorithmInspectorDialog::AlgorithmInspectorDialog(TaskManager* manager,
                                                   ThemeMode theme,
                                                   QWidget* parent)
    : QDialog(parent), m_manager(manager), m_theme(theme) {
    setWindowTitle(QStringLiteral("DSA & Smart Priority Inspector"));
    setMinimumSize(640, 500);
    setModal(true);

    const ThemePalette p = Theme::palette(m_theme);
    const AlgorithmMetrics m = m_manager->metrics();
    const TaskStats s = m_manager->computeStats();

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(20, 18, 20, 18);
    root->setSpacing(14);

    auto* title = new QLabel(QStringLiteral("Algorithms, Data Structures & Scoring Engine"), this);
    QFont tf = title->font();
    tf.setPointSize(14);
    tf.setBold(true);
    title->setFont(tf);
    root->addWidget(title);

    auto* subtitle = new QLabel(
        QStringLiteral("Live telemetry from C++ std::vector, std::sort, linear search, and std::stack undo history."),
        this);
    subtitle->setStyleSheet(QStringLiteral("color: %1; font-size: 12px;").arg(p.textMuted.name()));
    root->addWidget(subtitle);

    auto* tabs = new QTabWidget(this);

    // Tab 1: Live DSA Metrics
    auto* metricsPage = new QWidget(tabs);
    auto* mpLayout = new QVBoxLayout(metricsPage);
    mpLayout->setContentsMargins(12, 12, 12, 12);
    mpLayout->setSpacing(12);

    auto makeMetricCard = [&](const QString& label, const QString& value, const QString& sub) {
        auto* card = new QFrame(metricsPage);
        card->setObjectName(QStringLiteral("KpiCard"));
        auto* vl = new QVBoxLayout(card);
        vl->setContentsMargins(12, 10, 12, 10);
        vl->setSpacing(2);
        auto* l = new QLabel(label, card);
        l->setStyleSheet(QStringLiteral("color: %1; font-size: 11px; font-weight: 700;").arg(p.textMuted.name()));
        auto* v = new QLabel(value, card);
        QFont vf = v->font();
        vf.setPointSize(15);
        vf.setBold(true);
        v->setFont(vf);
        v->setStyleSheet(QStringLiteral("color: %1;").arg(p.accent.name()));
        auto* subLbl = new QLabel(sub, card);
        subLbl->setStyleSheet(QStringLiteral("color: %1; font-size: 11px;").arg(p.textMuted.name()));
        vl->addWidget(l);
        vl->addWidget(v);
        vl->addWidget(subLbl);
        return card;
    };

    auto* grid = new QGridLayout();
    grid->setSpacing(10);
    grid->addWidget(makeMetricCard(
        QStringLiteral("STD::VECTOR STORAGE"),
        QStringLiteral("%1 / %2").arg(m.vectorSize).arg(m.vectorCapacity),
        QStringLiteral("size / allocated capacity (O(1) amortized push)")), 0, 0);
    grid->addWidget(makeMetricCard(
        QStringLiteral("STD::SORT COMPARISONS"),
        QStringLiteral("%1 ops").arg(m.lastSortComparisons),
        QStringLiteral("Elapsed: %1 us  (O(n log n) Introsort)").arg(QString::number(m.lastSortMicroseconds, 'f', 1))), 0, 1);
    grid->addWidget(makeMetricCard(
        QStringLiteral("LINEAR SEARCH SCAN"),
        QStringLiteral("%1 -> %2").arg(m.lastSearchScanned).arg(m.lastSearchMatched),
        QStringLiteral("Elapsed: %1 us  (O(n) substring match)").arg(QString::number(m.lastSearchMicroseconds, 'f', 1))), 1, 0);
    grid->addWidget(makeMetricCard(
        QStringLiteral("UNDO / REDO STACKS"),
        QStringLiteral("%1 / %2").arg(m.undoDepth).arg(m.redoDepth),
        QStringLiteral("std::stack snapshots (LIFO, max 40)")), 1, 1);
    mpLayout->addLayout(grid);

    auto* info = new QTextBrowser(metricsPage);
    info->setOpenExternalLinks(false);
    info->setStyleSheet(QStringLiteral("border: 1px solid %1; border-radius: 8px; background: %2; padding: 8px;")
                            .arg(p.border.name(), p.surfaceAlt.name()));
    info->setHtml(QStringLiteral(
        "<h4 style='margin:0 0 6px 0;'>Proposal DSA Mapping (Sections 5.1 – 5.4)</h4>"
        "<table width='100%' cellspacing='4' cellpadding='4' style='font-size:12px;'>"
        "<tr><th align='left'>Concept</th><th align='left'>Implementation</th><th align='left'>Complexity</th></tr>"
        "<tr><td><b>Sorting (5.1)</b></td><td><code>std::sort</code> custom comparator on SmartScore, DueDate, Priority</td><td>O(n log n)</td></tr>"
        "<tr><td><b>Smart Priority (5.2)</b></td><td>Rule-based formula (base + urgency boost + overdue penalty + quick-win)</td><td>O(1) per task</td></tr>"
        "<tr><td><b>Linear Search (5.3)</b></td><td>Case-insensitive scan across title, category, notes, tags</td><td>O(n &middot; m)</td></tr>"
        "<tr><td><b>Dynamic Array (5.4)</b></td><td><code>std::vector&lt;Task&gt;</code> contiguous heap buffer</td><td>O(1) access</td></tr>"
        "<tr><td><b>Undo/Redo (Bonus)</b></td><td>Two <code>std::stack&lt;UndoSnapshot&gt;</code> LIFO stacks</td><td>O(1) push/pop</td></tr>"
        "</table>"
        "<p style='margin-top:8px;font-size:12px;color:%1;'>"
        "<b>Last operation:</b> %2 &nbsp;|&nbsp; <b>Active Tasks:</b> %3 &nbsp;|&nbsp; <b>Estimated Pending Work:</b> %4 min"
        "</p>")
        .arg(p.textMuted.name(), m.lastOperation.toHtmlEscaped())
        .arg(s.pending)
        .arg(s.pendingMinutes));
    mpLayout->addWidget(info, 1);
    tabs->addTab(metricsPage, QStringLiteral("Live DSA Telemetry"));

    // Tab 2: Tune Scoring Formula Weights
    auto* weightsPage = new QWidget(tabs);
    auto* wpLayout = new QVBoxLayout(weightsPage);
    wpLayout->setContentsMargins(14, 14, 14, 14);
    wpLayout->setSpacing(12);

    auto* formulaBanner = new QLabel(
        QStringLiteral("SmartScore = (UserPriority x Base) + UrgencyBoost(dueDate) + OverduePenalty + QuickWinBonus"),
        weightsPage);
    formulaBanner->setWordWrap(true);
    formulaBanner->setStyleSheet(
        QStringLiteral("background: %1; color: %2; padding: 10px 12px; border-radius: 8px; font-weight: 700; font-size: 12px;")
            .arg(p.accentSoft.name(), p.accent.name()));
    wpLayout->addWidget(formulaBanner);

    const PriorityWeights w = m_manager->weights();
    auto* form = new QFormLayout();
    form->setHorizontalSpacing(14);
    form->setVerticalSpacing(10);

    auto makeSpin = [&](int val, int minV, int maxV, const QString& suffix) {
        auto* sp = new QSpinBox(weightsPage);
        sp->setRange(minV, maxV);
        sp->setValue(val);
        sp->setSuffix(suffix);
        return sp;
    };

    m_baseMultSpin = makeSpin(w.baseMultiplier, 1, 30, QStringLiteral(" pts / level"));
    m_overdueBoostSpin = makeSpin(w.overdueBaseBoost, 0, 100, QStringLiteral(" pts"));
    m_overduePerDaySpin = makeSpin(w.overduePerDayPenalty, 0, 20, QStringLiteral(" pts / day"));
    m_dueTodaySpin = makeSpin(w.dueTodayBoost, 0, 100, QStringLiteral(" pts"));
    m_due3DaysSpin = makeSpin(w.dueSoon3DaysBoost, 0, 100, QStringLiteral(" pts"));
    m_due7DaysSpin = makeSpin(w.dueWithin7DaysBoost, 0, 100, QStringLiteral(" pts"));
    m_quickWinCheck = new QCheckBox(QStringLiteral("Enable Quick-Win Bonus (tasks <= 30 min due within 3 days)"), weightsPage);
    m_quickWinCheck->setChecked(w.enableQuickWinBonus);
    m_quickWinSpin = makeSpin(w.quickWinBonusPoints, 0, 25, QStringLiteral(" pts"));

    form->addRow(QStringLiteral("Base Priority Multiplier"), m_baseMultSpin);
    form->addRow(QStringLiteral("Overdue Base Boost"), m_overdueBoostSpin);
    form->addRow(QStringLiteral("Overdue Daily Escalation"), m_overduePerDaySpin);
    form->addRow(QStringLiteral("Due Today Boost"), m_dueTodaySpin);
    form->addRow(QStringLiteral("Due Within 1–3 Days"), m_due3DaysSpin);
    form->addRow(QStringLiteral("Due Within 4–7 Days"), m_due7DaysSpin);
    form->addRow(QStringLiteral("Quick-Win Toggle"), m_quickWinCheck);
    form->addRow(QStringLiteral("Quick-Win Bonus"), m_quickWinSpin);
    wpLayout->addLayout(form);
    wpLayout->addStretch();

    auto* wBtnRow = new QHBoxLayout();
    auto* resetBtn = new QPushButton(QStringLiteral("Restore Defaults"), weightsPage);
    auto* applyBtn = new QPushButton(QStringLiteral("Apply & Recalculate"), weightsPage);
    applyBtn->setObjectName(QStringLiteral("PrimaryButton"));
    wBtnRow->addWidget(resetBtn);
    wBtnRow->addStretch();
    wBtnRow->addWidget(applyBtn);
    wpLayout->addLayout(wBtnRow);

    connect(resetBtn, &QPushButton::clicked, this, &AlgorithmInspectorDialog::resetWeights);
    connect(applyBtn, &QPushButton::clicked, this, &AlgorithmInspectorDialog::applyWeights);
    tabs->addTab(weightsPage, QStringLiteral("Scoring Formula Weights"));

    root->addWidget(tabs, 1);

    auto* closeRow = new QHBoxLayout();
    closeRow->addStretch();
    auto* closeBtn = new QPushButton(QStringLiteral("Close"), this);
    connect(closeBtn, &QPushButton::clicked, this, &QDialog::accept);
    closeRow->addWidget(closeBtn);
    root->addLayout(closeRow);
}

void AlgorithmInspectorDialog::applyWeights() {
    PriorityWeights w = m_manager->weights();
    w.baseMultiplier = m_baseMultSpin->value();
    w.overdueBaseBoost = m_overdueBoostSpin->value();
    w.overduePerDayPenalty = m_overduePerDaySpin->value();
    w.dueTodayBoost = m_dueTodaySpin->value();
    w.dueSoon3DaysBoost = m_due3DaysSpin->value();
    w.dueWithin7DaysBoost = m_due7DaysSpin->value();
    w.enableQuickWinBonus = m_quickWinCheck->isChecked();
    w.quickWinBonusPoints = m_quickWinSpin->value();
    m_manager->setWeights(w);
    accept();
}

void AlgorithmInspectorDialog::resetWeights() {
    const PriorityWeights def;
    m_baseMultSpin->setValue(def.baseMultiplier);
    m_overdueBoostSpin->setValue(def.overdueBaseBoost);
    m_overduePerDaySpin->setValue(def.overduePerDayPenalty);
    m_dueTodaySpin->setValue(def.dueTodayBoost);
    m_due3DaysSpin->setValue(def.dueSoon3DaysBoost);
    m_due7DaysSpin->setValue(def.dueWithin7DaysBoost);
    m_quickWinCheck->setChecked(def.enableQuickWinBonus);
    m_quickWinSpin->setValue(def.quickWinBonusPoints);
}

} // namespace sptm
