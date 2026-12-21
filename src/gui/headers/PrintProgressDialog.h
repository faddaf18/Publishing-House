#pragma once
#include <QDialog>

class QDoubleSpinBox;
class QLabel;
class QProgressBar;

                                                                                                       
                                                                             
class PrintProgressDialog : public QDialog {
    Q_OBJECT
    long long printedBefore_;
    long long total_;
    QDoubleSpinBox* spin_;
    QLabel* info_;
    QProgressBar* bar_;

    void shiftByPercent(int percent);                                      
    void updateInfo();
public:
    PrintProgressDialog(long long printed, long long total, QWidget* parent = nullptr);
    long long printedPages() const;
};
