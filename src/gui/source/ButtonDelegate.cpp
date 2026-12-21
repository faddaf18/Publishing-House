#include "gui/headers/ButtonDelegate.h"
#include <QApplication>
#include <QEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QStyleOptionButton>

ButtonDelegate::ButtonDelegate(QString text, QObject* parent)
    : QStyledItemDelegate(parent), text_(std::move(text)) {}

void ButtonDelegate::paint(QPainter* painter, const QStyleOptionViewItem& option,
                           const QModelIndex& index) const {
    QStyledItemDelegate::paint(painter, option, index);                                         

    QStyleOptionButton button;
    button.rect = option.rect.adjusted(3, 2, -3, -2);
    button.text = text_;
    button.state = QStyle::State_Enabled | QStyle::State_Raised;
    const QStyle* style = option.widget ? option.widget->style() : QApplication::style();
    style->drawControl(QStyle::CE_PushButton, &button, painter, option.widget);
}

QSize ButtonDelegate::sizeHint(const QStyleOptionViewItem& option, const QModelIndex&) const {
    return QSize(option.fontMetrics.horizontalAdvance(text_) + 28, option.fontMetrics.height() + 12);
}

bool ButtonDelegate::editorEvent(QEvent* event, QAbstractItemModel*, const QStyleOptionViewItem& option,
                                 const QModelIndex& index) {
    if (event->type() == QEvent::MouseButtonRelease) {
        const auto* mouse = static_cast<const QMouseEvent*>(event);
        if (mouse->button() == Qt::LeftButton && option.rect.contains(mouse->position().toPoint())) {
            emit clicked(index);
            return true;
        }
    }
    return false;
}
