#pragma once

#include <QFrame>

class QLabel;
class QPushButton;
class QTimer;

namespace sptm {

class FocusTimerWidget : public QFrame {
    Q_OBJECT

public:
    explicit FocusTimerWidget(QWidget* parent = nullptr);

    void setTargetTask(const QString& taskId, const QString& title, int score);

signals:
    void completeRequested(const QString& taskId);

private slots:
    void onTick();
    void onStartPause();
    void onReset();

private:
    void refreshDisplay();

    QString m_taskId;
    QTimer* m_timer = nullptr;
    int m_remainingSeconds = 25 * 60;
    bool m_running = false;

    QLabel* m_taskTitleLbl = nullptr;
    QLabel* m_scoreLbl = nullptr;
    QLabel* m_clockLbl = nullptr;
    QPushButton* m_startBtn = nullptr;
    QPushButton* m_resetBtn = nullptr;
    QPushButton* m_doneBtn = nullptr;
};

} // namespace sptm
