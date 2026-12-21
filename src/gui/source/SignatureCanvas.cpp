#include "gui/headers/SignatureCanvas.h"
#include <QBuffer>
#include <QByteArray>
#include <QMouseEvent>
#include <QPainter>
#include <QPen>

namespace {
const int kWidth = 420;
const int kHeight = 170;
}

SignatureCanvas::SignatureCanvas(QWidget* parent)
    : QWidget(parent), image_(kWidth, kHeight, QImage::Format_RGB32) {
    image_.fill(Qt::white);
    setFixedSize(kWidth, kHeight);
    setCursor(Qt::CrossCursor);
}

void SignatureCanvas::setReadOnly(bool readOnly) {
    readOnly_ = readOnly;
    setCursor(readOnly ? Qt::ArrowCursor : Qt::CrossCursor);
}

void SignatureCanvas::clear() {
    image_.fill(Qt::white);
    hasInk_ = false;
    update();
}

void SignatureCanvas::loadPng(std::string_view png) {
    QImage loaded;
    if (png.empty() ||
        !loaded.loadFromData(reinterpret_cast<const uchar*>(png.data()), static_cast<int>(png.size()), "PNG")) {
        clear();
        return;
    }
    image_.fill(Qt::white);
    QPainter painter(&image_);
    const QImage scaled = loaded.size() == image_.size()
                              ? loaded
                              : loaded.scaled(image_.size(), Qt::KeepAspectRatio, Qt::SmoothTransformation);
    painter.drawImage((kWidth - scaled.width()) / 2, (kHeight - scaled.height()) / 2, scaled);
    hasInk_ = true;
    update();
}

std::string SignatureCanvas::toPng() const {
    if (!hasInk_) return {};
    QByteArray bytes;
    QBuffer buffer(&bytes);
    buffer.open(QIODevice::WriteOnly);
    image_.save(&buffer, "PNG");
    return std::string(bytes.constData(), static_cast<std::size_t>(bytes.size()));
}

void SignatureCanvas::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.drawImage(0, 0, image_);
    painter.setPen(QPen(Qt::gray, 1));
    painter.drawRect(0, 0, width() - 1, height() - 1);
                            
    painter.setPen(QPen(QColor(200, 200, 200), 1, Qt::DashLine));
    painter.drawLine(15, height() - 35, width() - 15, height() - 35);
    if (!hasInk_ && !readOnly_) {
        painter.setPen(QColor(170, 170, 170));
        painter.drawText(rect(), Qt::AlignCenter, "Распишитесь здесь");
    }
}

void SignatureCanvas::mousePressEvent(QMouseEvent* event) {
    if (readOnly_ || event->button() != Qt::LeftButton) return;
    drawing_ = true;
    last_ = event->position().toPoint();
    QPainter painter(&image_);                                
    painter.setPen(QPen(Qt::black, 3, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter.drawPoint(last_);
    hasInk_ = true;
    update();
}

void SignatureCanvas::mouseMoveEvent(QMouseEvent* event) {
    if (!drawing_) return;
    const QPoint now = event->position().toPoint();
    QPainter painter(&image_);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(QPen(Qt::black, 3, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter.drawLine(last_, now);
    last_ = now;
    update();
}

void SignatureCanvas::mouseReleaseEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton) drawing_ = false;
}
