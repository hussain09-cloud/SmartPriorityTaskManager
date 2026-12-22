#pragma once

#include "Theme.h"
#include <QStyledItemDelegate>

namespace sptm {

class TaskItemDelegate : public QStyledItemDelegate {
    Q_OBJECT

public:
    explicit TaskItemDelegate(QObject* parent = nullptr);

    void setThemeMode(ThemeMode mode) { m_theme = mode; }

    void paint(QPainter* painter,
               const QStyleOptionViewItem& option,
               const QModelIndex& index) const override;

    QSize sizeHint(const QStyleOptionViewItem& option,
                   const QModelIndex& index) const override;

private:
    ThemeMode m_theme = ThemeMode::Light;
};

} // namespace sptm
