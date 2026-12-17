#pragma once
#include <QByteArray>
#include <QMap>
#include <QString>

namespace PdfExporter {
                                                                                   
bool exportHtml(const QString& html, const QMap<QString, QByteArray>& images, const QString& path,
                const QString& title, QString* error = nullptr);
}
