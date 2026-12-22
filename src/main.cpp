#include <QApplication>
#include <QCoreApplication>
#include "core/headers/Logger.h"
#include "gui/headers/MainWindow.h"
#include "gui/headers/Theme.h"
#include <exception>
#include <format>

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);

    QCoreApplication::setOrganizationName("BSUIR");
    QCoreApplication::setApplicationName("PublishingHouse");
    const std::string logPath =
        (QCoreApplication::applicationDirPath() + "/logs/publishing_house.log").toStdString();
    Logger::setLogFilePath(logPath);
    Logger::info("APP", "Приложение запущено");

    try {
        Theme::apply(app);
        MainWindow window;
        if (!window.login()) {
            Logger::info("APP", "Окно входа закрыто; приложение завершает работу");
            return 0;
        }
        Logger::info("APP", "Пользователь вошёл; открыто главное окно");
        window.show();
        const int result = QApplication::exec();
        Logger::info("APP", std::format("Приложение завершено; код возврата={}", result));
        return result;
    } catch (const std::exception& error) {
        Logger::error("APP_FATAL", error.what());
    } catch (...) {
        Logger::error("APP_FATAL", "Возникло неизвестное необработанное исключение");
    }
    return 1;
}
