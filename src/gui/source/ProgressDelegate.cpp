#include "gui/headers/ProgressDelegate.h"
#include <QApplication>
#include <QColor>
#include <QPainter>
#include <QPen>
#include <QRectF>
#include <algorithm>

                                                                                                   
void ProgressDelegate::paint(QPainter* painter, const QStyleOptionViewItem& option,
                             const QModelIndex& index) const {
    QStyleOptionViewItem background = option;
    initStyleOption(&background, index);
    background.text.clear();                                                                   
    const QStyle* style = option.widget ? option.widget->style() : QApplication::style();
    style->drawControl(QStyle::CE_ItemViewItem, &background, painter, option.widget);

    int percent = index.data(Qt::UserRole + 1).toInt();
    percent = std::clamp(percent, 0, 100);

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    const QRectF track = QRectF(option.rect).adjusted(6, 6, -6, -6);
    painter->setPen(QPen(QColor("#D9CBB3"), 1));
    painter->setBrush(QColor("#FBF7EE"));
    painter->drawRoundedRect(track, 3, 3);

    QRectF fill = track.adjusted(1, 1, -1, -1);
    fill.setWidth(fill.width() * percent / 100.0);
    if (percent > 0) {
        painter->setPen(Qt::NoPen);
        painter->setBrush(QColor("#7A1F2B"));
        painter->drawRoundedRect(fill, 2, 2);
    }

    const QString text = QString::number(percent) + " %";
    painter->setPen(QColor("#2B2118"));
    painter->drawText(track, Qt::AlignCenter, text);                                   
    painter->setClipRect(fill);
    painter->setPen(QColor("#FBF7EE"));
    painter->drawText(track, Qt::AlignCenter, text);                                        
    painter->restore();
}

QSize ProgressDelegate::sizeHint(const QStyleOptionViewItem& option, const QModelIndex&) const {
    return QSize(130, option.fontMetrics.height() + 14);
}
