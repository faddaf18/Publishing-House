#pragma once
                                                                                   
#include <QImage>
#include <QPoint>
#include <QWidget>
#include <string>
#include <string_view>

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
    void loadPng(std::string_view png);                                      
    std::string toPng() const;                                                                 

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
};
