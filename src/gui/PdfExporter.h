#pragma once
#include <QByteArray>
#include <QMap>
#include <QString>

namespace PdfExporter {
// HTML -> PDF (A4). images: имя -> PNG-данные для тегов <img src="имя"> (подписи).
bool exportHtml(const QString& html, const QMap<QString, QByteArray>& images, const QString& path,
                const QString& title, QString* error = nullptr);
}
