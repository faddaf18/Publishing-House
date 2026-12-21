#include "gui/headers/CoverRenderer.h"
#include <QColor>
#include <QFont>
#include <QImage>
#include <QLinearGradient>
#include <QBrush>
#include <QPainter>
#include <QPen>
#include <QRectF>

QPixmap CoverRenderer::render(const QString& title, const QString& author, std::string_view png, const QSize& size) {
    QPixmap pixmap(size);
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setRenderHint(QPainter::SmoothPixmapTransform, true);

    if (QImage image; !png.empty() &&
        image.loadFromData(reinterpret_cast<const uchar*>(png.data()), static_cast<int>(png.size()), "PNG")) {
                                                                    
        pixmap.fill(QColor("#EFE6D3"));
        const QImage scaled = image.scaled(size, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        painter.drawImage((size.width() - scaled.width()) / 2, (size.height() - scaled.height()) / 2, scaled);
    } else {
                                                                  
        QLinearGradient gradient(0, 0, 0, size.height());
        gradient.setColorAt(0.0, QColor("#8F2633"));
        gradient.setColorAt(1.0, QColor("#4E1119"));
        painter.fillRect(QRectF(QPointF(0, 0), QSizeF(size)), gradient);

        const double margin = size.width() * 0.07;
        painter.setPen(QPen(QColor("#D8B66A"), 2));
        painter.setBrush(Qt::NoBrush);
        painter.drawRect(QRectF(margin, margin, size.width() - 2 * margin, size.height() - 2 * margin));

        QFont titleFont;
        titleFont.setFamilies({"Playfair Display", "Georgia", "Times New Roman"});
        titleFont.setBold(true);
        titleFont.setPixelSize(qMax(10, size.height() / 11));
        painter.setFont(titleFont);
        painter.setPen(QColor("#F4EDE0"));
        const QRectF titleRect(margin * 1.8, size.height() * 0.16, size.width() - margin * 3.6, size.height() * 0.50);
        painter.drawText(titleRect, Qt::AlignCenter | Qt::TextWordWrap, title);

        painter.setPen(QPen(QColor("#D8B66A"), 1));
        painter.drawLine(QPointF(size.width() * 0.3, size.height() * 0.70), QPointF(size.width() * 0.7, size.height() * 0.70));

        QFont authorFont = titleFont;
        authorFont.setBold(false);
        authorFont.setPixelSize(qMax(8, size.height() / 17));
        painter.setFont(authorFont);
        painter.setPen(QColor("#E9D9B8"));
        const QRectF authorRect(margin * 1.5, size.height() * 0.73, size.width() - margin * 3.0, size.height() * 0.18);
        painter.drawText(authorRect, Qt::AlignHCenter | Qt::AlignTop | Qt::TextWordWrap, author);
    }
    painter.setPen(QPen(QColor("#D9CBB3"), 1));
    painter.setBrush(Qt::NoBrush);
    painter.drawRect(QRectF(0.5, 0.5, size.width() - 1.0, size.height() - 1.0));
    painter.end();                                            
    return pixmap;
}
