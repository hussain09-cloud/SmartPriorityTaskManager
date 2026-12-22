#include "UrgencyBoardWidgets.h"

#include <QApplication>
#include <QDrag>
#include <QDragEnterEvent>
#include <QDragLeaveEvent>
#include <QDropEvent>
#include <QMimeData>
#include <QMouseEvent>

namespace sptm {

static constexpr const char* kTaskMimeType = "application/x-sptm-task-id";

BoardCardWidget::BoardCardWidget(const QString& taskId, QWidget* parent)
    : QFrame(parent), m_taskId(taskId) {
    setObjectName(QStringLiteral("BoardCard"));
    setCursor(Qt::OpenHandCursor);
}

void BoardCardWidget::mousePressEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton) {
        m_dragStartPos = event->pos();
    }
    QFrame::mousePressEvent(event);
}

void BoardCardWidget::mouseMoveEvent(QMouseEvent* event) {
    if (!(event->buttons() & Qt::LeftButton)) {
        return;
    }
    if ((event->pos() - m_dragStartPos).manhattanLength() < QApplication::startDragDistance()) {
        return;
    }

    auto* drag = new QDrag(this);
    auto* mime = new QMimeData();
    mime->setData(QString::fromLatin1(kTaskMimeType), m_taskId.toUtf8());
    drag->setMimeData(mime);

    QPixmap pix = grab();
    drag->setPixmap(pix.scaledToWidth(qMin(220, pix.width()), Qt::SmoothTransformation));
    drag->setHotSpot(QPoint(qMin(110, pix.width() / 2), 20));
    setCursor(Qt::ClosedHandCursor);
    drag->exec(Qt::MoveAction);
    setCursor(Qt::OpenHandCursor);
}

BoardColumnWidget::BoardColumnWidget(UrgencyTier targetTier,
                                     ThemeMode theme,
                                     QWidget* parent)
    : QFrame(parent), m_targetTier(targetTier), m_theme(theme) {
    setObjectName(QStringLiteral("BoardColumn"));
    setAcceptDrops(true);
    setMinimumWidth(176);
}

void BoardColumnWidget::setDropHighlighted(bool active) {
    if (active) {
        const ThemePalette p = Theme::palette(m_theme);
        setStyleSheet(QStringLiteral("QFrame#BoardColumn { border: 2px dashed %1; background-color: %2; }")
                          .arg(p.accent.name(), p.accentSoft.name()));
    } else {
        setStyleSheet(QString());
    }
}

void BoardColumnWidget::dragEnterEvent(QDragEnterEvent* event) {
    if (event->mimeData()->hasFormat(QString::fromLatin1(kTaskMimeType))) {
        setDropHighlighted(true);
        event->acceptProposedAction();
    }
}

void BoardColumnWidget::dragLeaveEvent(QDragLeaveEvent* event) {
    setDropHighlighted(false);
    QFrame::dragLeaveEvent(event);
}

void BoardColumnWidget::dropEvent(QDropEvent* event) {
    setDropHighlighted(false);
    if (!event->mimeData()->hasFormat(QString::fromLatin1(kTaskMimeType))) {
        return;
    }
    const QString id = QString::fromUtf8(event->mimeData()->data(QString::fromLatin1(kTaskMimeType)));
    if (!id.isEmpty()) {
        emit taskDropped(id, m_targetTier);
    }
    event->acceptProposedAction();
}

} // namespace sptm
