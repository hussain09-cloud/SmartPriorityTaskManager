#include "FocusTimerWidget.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QTimer>
#include <QVBoxLayout>

namespace sptm {

FocusTimerWidget::FocusTimerWidget(QWidget* parent)
    : QFrame(parent) {
    setObjectName(QStringLiteral("FocusCard"));

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(12, 11, 12, 11);
    layout->setSpacing(6);

    auto* headerRow = new QHBoxLayout();
    auto* kicker = new QLabel(QStringLiteral("SMART FOCUS NEXT"), this);
    QFont kf = kicker->font();
    kf.setPointSize(8);
    kf.setBold(true);
    kicker->setFont(kf);
    headerRow->addWidget(kicker);
    headerRow->addStretch();

    m_scoreLbl = new QLabel(QStringLiteral("--"), this);
    QFont scf = m_scoreLbl->font();
    scf.setPointSize(8);
    scf.setBold(true);
    m_scoreLbl->setFont(scf);
    headerRow->addWidget(m_scoreLbl);
    layout->addLayout(headerRow);

    m_taskTitleLbl = new QLabel(QStringLiteral("All caught up!"), this);
    m_taskTitleLbl->setWordWrap(true);
    QFont tf = m_taskTitleLbl->font();
    tf.setPointSize(9);
    tf.setBold(true);
    m_taskTitleLbl->setFont(tf);
    layout->addWidget(m_taskTitleLbl);

    auto* timerRow = new QHBoxLayout();
    timerRow->setSpacing(6);
    m_clockLbl = new QLabel(QStringLiteral("25:00"), this);
    QFont cf = m_clockLbl->font();
    cf.setPointSize(13);
    cf.setBold(true);
    m_clockLbl->setFont(cf);
    timerRow->addWidget(m_clockLbl);
    timerRow->addStretch();

    m_startBtn = new QPushButton(QStringLiteral("Start"), this);
    m_startBtn->setCursor(Qt::PointingHandCursor);
    m_resetBtn = new QPushButton(QStringLiteral("Reset"), this);
    m_resetBtn->setCursor(Qt::PointingHandCursor);
    timerRow->addWidget(m_startBtn);
    timerRow->addWidget(m_resetBtn);
    layout->addLayout(timerRow);

    m_doneBtn = new QPushButton(QStringLiteral("Complete Top Task"), this);
    m_doneBtn->setCursor(Qt::PointingHandCursor);
    layout->addWidget(m_doneBtn);

    m_timer = new QTimer(this);
    m_timer->setInterval(1000);
    connect(m_timer, &QTimer::timeout, this, &FocusTimerWidget::onTick);
    connect(m_startBtn, &QPushButton::clicked, this, &FocusTimerWidget::onStartPause);
    connect(m_resetBtn, &QPushButton::clicked, this, &FocusTimerWidget::onReset);
    connect(m_doneBtn, &QPushButton::clicked, this, [this]() {
        if (!m_taskId.isEmpty()) {
            emit completeRequested(m_taskId);
        }
    });
}

void FocusTimerWidget::setTargetTask(const QString& taskId, const QString& title, int score) {
    m_taskId = taskId;
    if (taskId.isEmpty()) {
        m_taskTitleLbl->setText(QStringLiteral("All caught up!"));
        m_scoreLbl->setText(QStringLiteral("0"));
        m_doneBtn->setEnabled(false);
    } else {
        m_taskTitleLbl->setText(title);
        m_scoreLbl->setText(QStringLiteral("Score %1").arg(score));
        m_doneBtn->setEnabled(true);
    }
}

void FocusTimerWidget::onTick() {
    if (m_remainingSeconds > 0) {
        --m_remainingSeconds;
        refreshDisplay();
    } else {
        m_timer->stop();
        m_running = false;
        m_startBtn->setText(QStringLiteral("Start"));
        m_clockLbl->setText(QStringLiteral("00:00!"));
    }
}

void FocusTimerWidget::onStartPause() {
    if (m_running) {
        m_timer->stop();
        m_running = false;
        m_startBtn->setText(QStringLiteral("Resume"));
    } else {
        if (m_remainingSeconds == 0) {
            m_remainingSeconds = 25 * 60;
        }
        m_timer->start();
        m_running = true;
        m_startBtn->setText(QStringLiteral("Pause"));
    }
}

void FocusTimerWidget::onReset() {
    m_timer->stop();
    m_running = false;
    m_remainingSeconds = 25 * 60;
    m_startBtn->setText(QStringLiteral("Start"));
    refreshDisplay();
}

void FocusTimerWidget::refreshDisplay() {
    const int mins = m_remainingSeconds / 60;
    const int secs = m_remainingSeconds % 60;
    m_clockLbl->setText(QStringLiteral("%1:%2")
                            .arg(mins, 2, 10, QLatin1Char('0'))
                            .arg(secs, 2, 10, QLatin1Char('0')));
}

} // namespace sptm
