#pragma once

#include <QPersistentModelIndex>
#include <QStyledItemDelegate>
#include <QTreeWidget>

enum BookmarkRole {
    BmId = Qt::UserRole,
    BmMethod,
    BmDescription,
    BmUrl,
    BmMeta,
    BmHay,
};

class BookmarkTree : public QTreeWidget
{
    Q_OBJECT

public:
    explicit BookmarkTree(QWidget *parent = nullptr);

    QModelIndex hoverIndex() const { return m_hover; }
    bool hoverOnRemove() const { return m_hoverRemove; }
    bool hoverOnEdit() const { return m_hoverEdit; }
    static QRect removeButtonRect(const QRect &itemRect);
    static QRect editButtonRect(const QRect &itemRect);

signals:
    void removeRequested(const QString &bookmarkId);
    void editRequested(const QString &bookmarkId);
    void enterPressed(QTreeWidgetItem *item);

protected:
    void keyPressEvent(QKeyEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void leaveEvent(QEvent *event) override;

private:
    bool onRemoveButton(const QPoint &pos, QModelIndex *index) const;
    bool onEditButton(const QPoint &pos, QModelIndex *index) const;
    void clearHover();

    QPersistentModelIndex m_hover;
    bool m_hoverRemove = false;
    bool m_hoverEdit = false;
    bool m_swallowRelease = false;
};

class BookmarkDelegate : public QStyledItemDelegate
{
public:
    using QStyledItemDelegate::QStyledItemDelegate;

    void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override;
    QSize sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const override;
};
