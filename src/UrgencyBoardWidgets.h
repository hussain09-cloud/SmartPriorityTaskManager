#pragma once

#include "Task.h"
#include "Theme.h"

#include <QFrame>
#include <QPoint>

namespace sptm {

/**
 * Draggable Kanban card representing a single task on the Urgency Board.
 * Dragging emits MIME type "application/x-sptm-task-id".
 */
class BoardCardWidget : public QFrame {
    Q_OBJECT

public:
    explicit BoardCardWidget(const QString& taskId, QWidget* parent = nullptr);

protected:
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;

private:
    QString m_taskId;
    QPoint m_dragStartPos;
};

/**
 * Drop-target column on the Urgency Board. Dropping a BoardCardWidget onto
 * this column emits taskDropped(taskId, targetTier).
 */
class BoardColumnWidget : public QFrame {
    Q_OBJECT

public:
    explicit BoardColumnWidget(UrgencyTier targetTier,
                               ThemeMode theme,
                               QWidget* parent = nullptr);

signals:
    void taskDropped(const QString& taskId, UrgencyTier targetTier);

protected:
    void dragEnterEvent(QDragEnterEvent* event) override;
    void dragLeaveEvent(QDragLeaveEvent* event) override;
    void dropEvent(QDropEvent* event) override;

private:
    void setDropHighlighted(bool active);

    UrgencyTier m_targetTier;
    ThemeMode m_theme;
};

} // namespace sptm
