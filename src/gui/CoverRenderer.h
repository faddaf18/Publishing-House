#pragma once
#include <QPixmap>
#include <QSize>
#include <QString>
#include <string>
#include <string_view>

                                                                                           
namespace CoverRenderer {
QPixmap render(const QString& title, const QString& author, std::string_view png, const QSize& size);
}
