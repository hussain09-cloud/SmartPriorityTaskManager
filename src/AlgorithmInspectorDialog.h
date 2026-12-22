#pragma once

#include "PriorityEngine.h"
#include "TaskManager.h"
#include "Theme.h"

#include <QDialog>

class QCheckBox;
class QSpinBox;

namespace sptm {

class AlgorithmInspectorDialog : public QDialog {
    Q_OBJECT

public:
    explicit AlgorithmInspectorDialog(TaskManager* manager,
                                      ThemeMode theme,
                                      QWidget* parent = nullptr);

private slots:
    void applyWeights();
    void resetWeights();

private:
    TaskManager* m_manager;
    ThemeMode m_theme;

    QSpinBox* m_baseMultSpin = nullptr;
    QSpinBox* m_overdueBoostSpin = nullptr;
    QSpinBox* m_overduePerDaySpin = nullptr;
    QSpinBox* m_dueTodaySpin = nullptr;
    QSpinBox* m_due3DaysSpin = nullptr;
    QSpinBox* m_due7DaysSpin = nullptr;
    QCheckBox* m_quickWinCheck = nullptr;
    QSpinBox* m_quickWinSpin = nullptr;
};

} // namespace sptm
