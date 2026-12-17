#pragma once
#include <QDialog>

class QDoubleSpinBox;
class QLabel;
class QProgressBar;

// Ввод хода печати: можно набрать число страниц или сдвинуть значение кнопками на 5, 10, 25, 50, 100 %
// от тиража в обе стороны. Новое значение вступает в силу после «Сохранить».
class PrintProgressDialog : public QDialog {
    Q_OBJECT
    long long printedBefore_;
    long long total_;
    QDoubleSpinBox* spin_;
    QLabel* info_;
    QProgressBar* bar_;

    void shiftByPercent(int percent);   // percent может быть отрицательным
    void updateInfo();
public:
    PrintProgressDialog(long long printed, long long total, QWidget* parent = nullptr);
    long long printedPages() const;
};
