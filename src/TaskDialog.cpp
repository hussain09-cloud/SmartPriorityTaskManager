#include "TaskDialog.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDateEdit>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSlider>
#include <QSpinBox>
#include <QVBoxLayout>

namespace sptm {

TaskDialog::TaskDialog(const QStringList& categories,
                       const PriorityWeights& weights,
                       ThemeMode theme,
                       const QDate& referenceDate,
                       const Task* existing,
                       QWidget* parent)
    : QDialog(parent),
      m_isEdit(existing != nullptr),
      m_engine(weights),
      m_theme(theme),
      m_referenceDate(referenceDate.isValid() ? referenceDate : QDate::currentDate()) {
    if (existing) {
        m_baseTask = *existing;
    } else {
        m_baseTask.id = Task::generateId();
        m_baseTask.userPriority = 3;
        m_baseTask.dueDate = m_referenceDate.addDays(1);
        m_baseTask.estimatedMinutes = 45;
        m_baseTask.createdAt = QDateTime::currentDateTime();
    }

    setWindowTitle(m_isEdit ? QStringLiteral("Edit Task") : QStringLiteral("New Task"));
    setMinimumWidth(520);
    setModal(true);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(20, 18, 20, 18);
    root->setSpacing(14);

    // Header
    auto* heading = new QLabel(m_isEdit ? QStringLiteral("Update Task Details")
                                        : QStringLiteral("Create a Smart Task"), this);
    QFont hf = heading->font();
    hf.setPointSize(14);
    hf.setBold(true);
    heading->setFont(hf);
    root->addWidget(heading);

    // Live smart priority preview card
    auto* previewCard = new QFrame(this);
    previewCard->setObjectName(QStringLiteral("Card"));
    auto* previewLayout = new QHBoxLayout(previewCard);
    previewLayout->setContentsMargins(14, 12, 14, 12);
    previewLayout->setSpacing(14);

    m_previewScoreLbl = new QLabel(QStringLiteral("0"), previewCard);
    m_previewScoreLbl->setAlignment(Qt::AlignCenter);
    m_previewScoreLbl->setFixedSize(64, 52);
    QFont sf = m_previewScoreLbl->font();
    sf.setPointSize(19);
    sf.setBold(true);
    m_previewScoreLbl->setFont(sf);
    previewLayout->addWidget(m_previewScoreLbl);

    auto* previewText = new QVBoxLayout();
    previewText->setSpacing(2);
    m_previewTierLbl = new QLabel(previewCard);
    QFont tf = m_previewTierLbl->font();
    tf.setBold(true);
    m_previewTierLbl->setFont(tf);
    m_previewBreakdownLbl = new QLabel(previewCard);
    m_previewBreakdownLbl->setWordWrap(true);
    previewText->addWidget(m_previewTierLbl);
    previewText->addWidget(m_previewBreakdownLbl);
    previewLayout->addLayout(previewText, 1);
    root->addWidget(previewCard);

    // Form fields
    auto* form = new QFormLayout();
    form->setHorizontalSpacing(14);
    form->setVerticalSpacing(11);
    form->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);

    m_titleEdit = new QLineEdit(m_baseTask.title, this);
    m_titleEdit->setPlaceholderText(QStringLiteral("e.g., Prepare DSA presentation slides"));
    form->addRow(QStringLiteral("Title *"), m_titleEdit);

    m_categoryCombo = new QComboBox(this);
    m_categoryCombo->setEditable(true);
    m_categoryCombo->addItems(categories);
    m_categoryCombo->setCurrentText(m_baseTask.category);
    form->addRow(QStringLiteral("Category"), m_categoryCombo);

    // Priority slider 1..5
    auto* prioRow = new QHBoxLayout();
    m_prioritySlider = new QSlider(Qt::Horizontal, this);
    m_prioritySlider->setRange(1, 5);
    m_prioritySlider->setTickPosition(QSlider::TicksBelow);
    m_prioritySlider->setTickInterval(1);
    m_prioritySlider->setValue(qBound(1, m_baseTask.userPriority, 5));
    m_priorityValueLbl = new QLabel(this);
    m_priorityValueLbl->setMinimumWidth(110);
    prioRow->addWidget(m_prioritySlider, 1);
    prioRow->addWidget(m_priorityValueLbl);
    form->addRow(QStringLiteral("User Priority"), prioRow);

    // Due date + checkbox + quick date chips
    auto* dueWrap = new QVBoxLayout();
    dueWrap->setSpacing(6);
    auto* dueTop = new QHBoxLayout();
    m_hasDueDateCheck = new QCheckBox(QStringLiteral("Set due date"), this);
    m_hasDueDateCheck->setChecked(m_baseTask.dueDate.isValid() || !m_isEdit);
    m_dueDateEdit = new QDateEdit(this);
    m_dueDateEdit->setCalendarPopup(true);
    m_dueDateEdit->setDisplayFormat(QStringLiteral("ddd, MMM d, yyyy"));
    m_dueDateEdit->setDate(m_baseTask.dueDate.isValid() ? m_baseTask.dueDate : m_referenceDate.addDays(1));
    m_dueDateEdit->setEnabled(m_hasDueDateCheck->isChecked());
    dueTop->addWidget(m_hasDueDateCheck);
    dueTop->addWidget(m_dueDateEdit, 1);
    dueWrap->addLayout(dueTop);

    auto* chipsRow = new QHBoxLayout();
    chipsRow->setSpacing(6);
    auto addChip = [&](const QString& label, int offset) {
        auto* btn = new QPushButton(label, this);
        btn->setCursor(Qt::PointingHandCursor);
        connect(btn, &QPushButton::clicked, this, [this, offset]() { applyQuickDate(offset); });
        chipsRow->addWidget(btn);
    };
    addChip(QStringLiteral("Today"), 0);
    addChip(QStringLiteral("Tomorrow"), 1);
    addChip(QStringLiteral("+3 Days"), 3);
    addChip(QStringLiteral("+1 Week"), 7);
    chipsRow->addStretch();
    dueWrap->addLayout(chipsRow);
    form->addRow(QStringLiteral("Due Date"), dueWrap);

    // Estimated duration + repeat + completed toggle
    auto* metaRow = new QHBoxLayout();
    m_estimateSpin = new QSpinBox(this);
    m_estimateSpin->setRange(5, 600);
    m_estimateSpin->setSingleStep(5);
    m_estimateSpin->setSuffix(QStringLiteral(" min"));
    m_estimateSpin->setValue(qMax(5, m_baseTask.estimatedMinutes));
    metaRow->addWidget(m_estimateSpin);
    metaRow->addSpacing(8);
    m_recurrenceCombo = new QComboBox(this);
    m_recurrenceCombo->addItem(QStringLiteral("No repeat"), static_cast<int>(Recurrence::None));
    m_recurrenceCombo->addItem(QStringLiteral("↻ Daily"), static_cast<int>(Recurrence::Daily));
    m_recurrenceCombo->addItem(QStringLiteral("↻ Weekly"), static_cast<int>(Recurrence::Weekly));
    m_recurrenceCombo->addItem(QStringLiteral("↻ Monthly"), static_cast<int>(Recurrence::Monthly));
    m_recurrenceCombo->setCurrentIndex(static_cast<int>(m_baseTask.recurrence));
    metaRow->addWidget(m_recurrenceCombo);
    metaRow->addSpacing(8);
    m_completedCheck = new QCheckBox(QStringLiteral("Completed"), this);
    m_completedCheck->setChecked(m_baseTask.completed);
    metaRow->addWidget(m_completedCheck);
    metaRow->addStretch();
    form->addRow(QStringLiteral("Estimate / Repeat"), metaRow);

    m_tagsEdit = new QLineEdit(m_baseTask.tagsJoined(), this);
    m_tagsEdit->setPlaceholderText(QStringLiteral("Comma-separated, e.g. DSA, Exam, Quick"));
    form->addRow(QStringLiteral("Tags"), m_tagsEdit);

    m_notesEdit = new QPlainTextEdit(m_baseTask.notes, this);
    m_notesEdit->setPlaceholderText(QStringLiteral("Optional notes, links, or checklist details..."));
    m_notesEdit->setMaximumHeight(92);
    form->addRow(QStringLiteral("Notes"), m_notesEdit);

    root->addLayout(form);

    // Buttons
    auto* btnRow = new QHBoxLayout();
    btnRow->addStretch();
    auto* cancelBtn = new QPushButton(QStringLiteral("Cancel"), this);
    auto* saveBtn = new QPushButton(m_isEdit ? QStringLiteral("Save Changes") : QStringLiteral("Add Task"), this);
    saveBtn->setObjectName(QStringLiteral("PrimaryButton"));
    saveBtn->setDefault(true);
    btnRow->addWidget(cancelBtn);
    btnRow->addWidget(saveBtn);
    root->addLayout(btnRow);

    connect(cancelBtn, &QPushButton::clicked, this, &QDialog::reject);
    connect(saveBtn, &QPushButton::clicked, this, &TaskDialog::onAcceptClicked);

    // Wire live preview signals
    connect(m_prioritySlider, &QSlider::valueChanged, this, &TaskDialog::updateLivePreview);
    connect(m_dueDateEdit, &QDateEdit::dateChanged, this, &TaskDialog::updateLivePreview);
    connect(m_hasDueDateCheck, &QCheckBox::toggled, this, [this](bool on) {
        m_dueDateEdit->setEnabled(on);
        updateLivePreview();
    });
    connect(m_estimateSpin, QOverload<int>::of(&QSpinBox::valueChanged), this, &TaskDialog::updateLivePreview);
    connect(m_completedCheck, &QCheckBox::toggled, this, &TaskDialog::updateLivePreview);

    updateLivePreview();
    m_titleEdit->setFocus();
}

void TaskDialog::applyQuickDate(int daysFromRef) {
    m_hasDueDateCheck->setChecked(true);
    m_dueDateEdit->setDate(m_referenceDate.addDays(daysFromRef));
    updateLivePreview();
}

void TaskDialog::updateLivePreview() {
    static const QStringList kNames = {
        QStringLiteral("1 — Low"),
        QStringLiteral("2 — Minor"),
        QStringLiteral("3 — Medium"),
        QStringLiteral("4 — High"),
        QStringLiteral("5 — Critical")
    };
    const int prio = m_prioritySlider->value();
    m_priorityValueLbl->setText(kNames.at(prio - 1));

    Task draft = buildTask();
    const PriorityBreakdown b = m_engine.evaluate(draft, m_referenceDate);

    const QColor fg = Theme::tierColor(b.tier, m_theme);
    const QColor bg = Theme::tierSoftBg(b.tier, m_theme);
    const ThemePalette pal = Theme::palette(m_theme);

    m_previewScoreLbl->setText(draft.completed ? QStringLiteral("✓") : QString::number(b.totalScore));
    m_previewScoreLbl->setStyleSheet(
        QStringLiteral("background-color: %1; color: %2; border-radius: 10px;")
            .arg(bg.name(), fg.name()));
    m_previewTierLbl->setText(QStringLiteral("Live Smart Priority: %1").arg(b.tierLabel));
    m_previewTierLbl->setStyleSheet(QStringLiteral("color: %1;").arg(fg.name()));
    m_previewBreakdownLbl->setText(b.explanation);
    m_previewBreakdownLbl->setStyleSheet(QStringLiteral("color: %1; font-size: 12px;").arg(pal.textMuted.name()));
}

void TaskDialog::onAcceptClicked() {
    if (m_titleEdit->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("Missing Title"),
                             QStringLiteral("Please enter a task title before saving."));
        m_titleEdit->setFocus();
        return;
    }
    accept();
}

Task TaskDialog::buildTask() const {
    Task t = m_baseTask;
    t.title = m_titleEdit->text().trimmed();
    t.notes = m_notesEdit->toPlainText().trimmed();
    t.category = m_categoryCombo->currentText().trimmed();
    if (t.category.isEmpty()) {
        t.category = QStringLiteral("General");
    }

    t.tags.clear();
    const QStringList rawTags = m_tagsEdit->text().split(QLatin1Char(','), Qt::SkipEmptyParts);
    for (const QString& tag : rawTags) {
        const QString clean = tag.trimmed();
        if (!clean.isEmpty()) {
            t.tags.append(clean);
        }
    }

    t.userPriority = m_prioritySlider->value();
    t.dueDate = m_hasDueDateCheck->isChecked() ? m_dueDateEdit->date() : QDate();
    t.estimatedMinutes = m_estimateSpin->value();
    t.recurrence = m_recurrenceCombo
                       ? static_cast<Recurrence>(m_recurrenceCombo->currentData().toInt())
                       : Recurrence::None;
    t.completed = m_completedCheck->isChecked();
    if (t.completed && !t.completedAt.isValid()) {
        t.completedAt = QDateTime::currentDateTime();
    } else if (!t.completed) {
        t.completedAt = QDateTime();
    }
    return t;
}

} // namespace sptm
