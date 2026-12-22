#pragma once

#include "PriorityEngine.h"
#include "Task.h"
#include "Theme.h"

#include <QDialog>

class QCheckBox;
class QComboBox;
class QDateEdit;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;
class QSlider;
class QSpinBox;

namespace sptm {

class TaskDialog : public QDialog {
    Q_OBJECT

public:
    explicit TaskDialog(const QStringList& categories,
                        const PriorityWeights& weights,
                        ThemeMode theme,
                        const QDate& referenceDate = QDate::currentDate(),
                        const Task* existing = nullptr,
                        QWidget* parent = nullptr);

    Task buildTask() const;

private slots:
    void updateLivePreview();
    void applyQuickDate(int daysFromRef);
    void onAcceptClicked();

private:
    Task m_baseTask;
    bool m_isEdit = false;
    PriorityEngine m_engine;
    ThemeMode m_theme;
    QDate m_referenceDate;

    QLineEdit* m_titleEdit = nullptr;
    QPlainTextEdit* m_notesEdit = nullptr;
    QComboBox* m_categoryCombo = nullptr;
    QLineEdit* m_tagsEdit = nullptr;
    QSlider* m_prioritySlider = nullptr;
    QLabel* m_priorityValueLbl = nullptr;
    QDateEdit* m_dueDateEdit = nullptr;
    QCheckBox* m_hasDueDateCheck = nullptr;
    QSpinBox* m_estimateSpin = nullptr;
    QComboBox* m_recurrenceCombo = nullptr;
    QCheckBox* m_completedCheck = nullptr;

    // Live smart score preview card
    QLabel* m_previewScoreLbl = nullptr;
    QLabel* m_previewTierLbl = nullptr;
    QLabel* m_previewBreakdownLbl = nullptr;
};

} // namespace sptm
