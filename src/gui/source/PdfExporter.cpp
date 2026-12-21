#include "gui/headers/PdfExporter.h"
#include <QFile>
#include <QFileInfo>
#include <QFont>
#include <QImage>
#include <QMarginsF>
#include <QPageLayout>
#include <QPageSize>
#include <QPdfWriter>
#include <QTextDocument>
#include <QUrl>

bool PdfExporter::exportHtml(const QString& html, const QMap<QString, QByteArray>& images,
                             const QString& path, const QString& title, QString* error) {
    QTextDocument document;
    document.setDefaultFont(QFont("Times New Roman", 12));
    for (auto it = images.constBegin(); it != images.constEnd(); ++it) {
        QImage image;
        if (image.loadFromData(it.value(), "PNG"))
            document.addResource(QTextDocument::ImageResource, QUrl(it.key()), image);
    }
    document.setHtml(html);

    QFile::remove(path);                                            
    {
        QPdfWriter writer(path);
        writer.setPageSize(QPageSize(QPageSize::A4));
        writer.setPageMargins(QMarginsF(20, 18, 15, 18), QPageLayout::Millimeter);
        writer.setTitle(title);
        writer.setCreator("Книжное издательство");
        document.print(&writer);
    }                                              

    if (QFileInfo(path).size() <= 0) {
        if (error) *error = "Не удалось создать файл: " + path;
        return false;
    }
    return true;
}
