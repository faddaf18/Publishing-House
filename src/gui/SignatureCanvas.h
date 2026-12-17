#pragma once
// Поле для подписи от руки: рисуется мышью, пером или пальцем на сенсорном экране.
#include <QImage>
#include <QPoint>
#include <QWidget>
#include <string>

class SignatureCanvas : public QWidget {
    Q_OBJECT
    QImage image_;
    QPoint last_;
    bool drawing_ = false;
    bool readOnly_ = false;
    bool hasInk_ = false;
public:
    explicit SignatureCanvas(QWidget* parent = nullptr);

    void setReadOnly(bool readOnly);
    void clear();
    bool hasInk() const { return hasInk_; }
    void loadPng(const std::string& png);   // показать уже сохранённую подпись
    std::string toPng() const;              // PNG-изображение; пустая строка, если подписи нет

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
};
