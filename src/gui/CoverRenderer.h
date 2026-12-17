#pragma once
#include <QPixmap>
#include <QSize>
#include <QString>
#include <string>

                                                                                           
namespace CoverRenderer {
QPixmap render(const QString& title, const QString& author, const std::string& png, const QSize& size);
}
