#pragma once

#include <QPersistentModelIndex>
#include <QStyledItemDelegate>
#include <QTreeWidget>

enum CookieRole {
    CkName = Qt::UserRole,
    CkValue,
    CkDomain,      // raw domain from cookie (e.g. ".github.com")
    CkPath,
    CkMeta,
    CkSite,        // normalized display site (e.g. "github.com")
    CkHay,         // lowercase search haystack
    CkIsGroup,     // bool: true for site header rows
    CkGroupCount,  // int: visible cookie count for site header rows
    CkActiveSite,  // bool: true when this site matches the active tab
    CkIsSession,   // bool: true when cookie has no expiry date
};

class CookieTree : public QTreeWidget
{
    Q_OBJECT

public:
    explicit CookieTree(QWidget *parent = nullptr);

    QModelIndex hoverIndex() const { return m_hover; }
    bool hoverOnRemove() const { return m_hoverRemove; }
    bool hoverOnEdit() const { return m_hoverEdit; }
    bool hoverOnClearSite() const { return m_hoverClearSite; }
    static QRect removeButtonRect(const QRect &itemRect);
    static QRect editButtonRect(const QRect &itemRect);
    static QRect clearSiteButtonRect(const QRect &itemRect);

signals:
    void removeRequested(const QString &name, const QString &domain, const QString &path);
    void editRequested(const QString &name, const QString &domain, const QString &path);
    void clearSiteRequested(const QString &site);
    void siteToggled(const QString &site, bool collapsed);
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
    bool onClearSiteButton(const QPoint &pos, QModelIndex *index) const;
    void clearHover();

    QPersistentModelIndex m_hover;
    bool m_hoverRemove = false;
    bool m_hoverEdit = false;
    bool m_hoverClearSite = false;
    bool m_swallowRelease = false;
};

class CookieDelegate : public QStyledItemDelegate
{
public:
    using QStyledItemDelegate::QStyledItemDelegate;

    void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override;
    QSize sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const override;
};
