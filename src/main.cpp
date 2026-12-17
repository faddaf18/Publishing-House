#include <QApplication>
#include <QCoreApplication>
#include "gui/MainWindow.h"
#include "gui/Theme.h"

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    // нужны для QSettings: по ним запоминаются положение окна, вкладка и последний логин
    QCoreApplication::setOrganizationName("BSUIR");
    QCoreApplication::setApplicationName("PublishingHouse");
    Theme::apply(app);   // оформление «Классика»

    MainWindow window;
    if (!window.login()) return 0;   // «Выход» в окне входа
    window.show();
    return app.exec();
}
