#include <QApplication>
#include <QCoreApplication>
#include "gui/headers/MainWindow.h"
#include "gui/headers/Theme.h"

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
                                                                                         
    QCoreApplication::setOrganizationName("BSUIR");
    QCoreApplication::setApplicationName("PublishingHouse");
    Theme::apply(app);                           

    MainWindow window;
    if (!window.login()) return 0;                          
    window.show();
    return QApplication::exec();
}
