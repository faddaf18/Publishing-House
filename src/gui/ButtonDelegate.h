#pragma once
// Рисует в ячейке таблицы кнопку и сообщает о щелчке по ней.
// Так в каждой строке получаются отдельные кнопки «Удалить» и «Изменить».
#include <QStyledItemDelegate>
#include <QString>

class ButtonDelegate : public QStyledItemDelegate {
    Q_OBJECT
    QString text_;
public:
    explicit ButtonDelegate(QString text, QObject* parent = nullptr);

    void paint(QPainter* painter, const QStyleOptionViewItem& option,
               const QModelIndex& index) const override;
    QSize sizeHint(const QStyleOptionViewItem& option, const QModelIndex& index) const override;
    bool editorEvent(QEvent* event, QAbstractItemModel* model, const QStyleOptionViewItem& option,
                     const QModelIndex& index) override;

signals:
    void clicked(const QModelIndex& index);
};
