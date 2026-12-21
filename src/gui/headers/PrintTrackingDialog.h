#pragma once
#include <QDialog>
#include "core/headers/PublishingHouse.h"

class QLabel;
class QProgressBar;
class QPushButton;
class QTableWidget;

                                                                                             
class PrintTrackingDialog : public QDialog {
    Q_OBJECT
    PublishingHouse& house_;
    int requestId_;
    int employeeId_;
    bool canEdit_;
    QLabel* info_;
    QProgressBar* bar_;
    QTableWidget* history_;
    QPushButton* statusBtn_;
    QPushButton* progressBtn_;
    QPushButton* extraBtn_;
    QPushButton* undoBtn_;

    void refresh();
    void changeStatus();
    void changeProgress();
    void changeExtra();
    void undoLastAction();
public:
    explicit PrintTrackingDialog(PublishingHouse& house, int requestId, int employeeId, bool canEdit,
                        QWidget* parent = nullptr);

signals:
    void changed();                                                                                             
    void exportRequested(int requestId);                                      
};
