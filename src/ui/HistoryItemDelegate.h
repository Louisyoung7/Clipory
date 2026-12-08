#pragma once

#include <QModelIndex>
#include <QRect>
#include <QStyledItemDelegate>

class QAbstractItemModel;
class QAbstractItemView;
class QEvent;
class QPainter;
class QStyleOptionViewItem;

// 列表项的数据角色。HistoryWindow 负责写入，委托负责绘制与命中判断。
namespace HistoryItemRole {
enum Role {
    Id = Qt::UserRole + 1,
    Favorite = Qt::UserRole + 2,
    Time = Qt::UserRole + 3,
    Tag = Qt::UserRole + 4,
    Content = Qt::UserRole + 5,
    Expanded = Qt::UserRole + 6,
};
}

// 绘制两行卡片：元信息（时间、类型标签、星标）与正文，图片项另加缩略图。
class HistoryItemDelegate : public QStyledItemDelegate
{
    Q_OBJECT

public:
    explicit HistoryItemDelegate(QAbstractItemView *view, QObject *parent = nullptr);

    void paint(QPainter *painter, const QStyleOptionViewItem &option,
               const QModelIndex &index) const override;
    QSize sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const override;
    bool editorEvent(QEvent *event, QAbstractItemModel *model, const QStyleOptionViewItem &option,
                     const QModelIndex &index) override;

signals:
    void starToggled(qint64 entryId);

private:
    QAbstractItemView *m_view = nullptr;

    QRect starRect(const QStyleOptionViewItem &option, const QModelIndex &index) const;
    QRect hitRect(const QStyleOptionViewItem &option, const QModelIndex &index) const;
};
