#pragma once
#include <QPixmap>
#include <QSize>
#include <QString>
#include <string>

// Обложки каталога: загруженное изображение или оформленная заставка с названием и автором
namespace CoverRenderer {
QPixmap render(const QString& title, const QString& author, const std::string& png, const QSize& size);
}
