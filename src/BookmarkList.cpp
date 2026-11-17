#include "BookmarkList.h"
#include "Theme.h"

#include <QApplication>
#include <QFontMetrics>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>

namespace {

constexpr int kPadX = 10;
constexpr int kPadY = 6;
constexpr int kGap = 2;

QFont smallFont(QFont font)
{
    if (font.pointSizeF() > 0)
        font.setPointSizeF(qMax(7.0, font.pointSizeF() * 0.85));
    return font;
}

}

BookmarkTree::BookmarkTree(QWidget *parent)
    : QTreeWidget(parent)
{
    viewport()->setMouseTracking(true);
}

QRect BookmarkTree::removeButtonRect(const QRect &itemRect)
{
    return QRect(itemRect.right() - 24, itemRect.bottom() - 23, 18, 18);
}

QRect BookmarkTree::editButtonRect(const QRect &itemRect)
{
    return QRect(itemRect.right() - 46, itemRect.bottom() - 23, 18, 18);
}

bool BookmarkTree::onRemoveButton(const QPoint &pos, QModelIndex *index) const
{
    const QModelIndex idx = indexAt(pos);
    if (index)
        *index = idx;
    return idx.isValid() && removeButtonRect(visualRect(idx)).contains(pos);
}

bool BookmarkTree::onEditButton(const QPoint &pos, QModelIndex *index) const
{
    const QModelIndex idx = indexAt(pos);
    if (index)
        *index = idx;
    return idx.isValid() && editButtonRect(visualRect(idx)).contains(pos);
}

void BookmarkTree::clearHover()
{
    if (m_hover.isValid() || m_hoverRemove || m_hoverEdit) {
        m_hover = QModelIndex();
        m_hoverRemove = false;
        m_hoverEdit = false;
        viewport()->unsetCursor();
        viewport()->update();
    }
}

void BookmarkTree::keyPressEvent(QKeyEvent *event)
{
    if ((event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter) && currentItem() && !currentItem()->isHidden()) {
        emit enterPressed(currentItem());
        return;
    }
    QTreeWidget::keyPressEvent(event);
}

void BookmarkTree::mouseMoveEvent(QMouseEvent *event)
{
    QTreeWidget::mouseMoveEvent(event);
    QModelIndex idx;
    const bool remove = onRemoveButton(event->position().toPoint(), &idx);
    const bool edit = onEditButton(event->position().toPoint(), &idx);
    if (idx != QModelIndex(m_hover) || remove != m_hoverRemove || edit != m_hoverEdit) {
        m_hover = idx;
        m_hoverRemove = remove;
        m_hoverEdit = edit;
        viewport()->setCursor((remove || edit) ? Qt::PointingHandCursor : Qt::ArrowCursor);
        viewport()->update();
    }
}

void BookmarkTree::mousePressEvent(QMouseEvent *event)
{
    QModelIndex idx;
    if (event->button() == Qt::LeftButton) {
        if (onRemoveButton(event->position().toPoint(), &idx)) {
            m_swallowRelease = true;
            emit removeRequested(idx.data(BmId).toString());
            return;
        }
        if (onEditButton(event->position().toPoint(), &idx)) {
            m_swallowRelease = true;
            emit editRequested(idx.data(BmId).toString());
            return;
        }
    }
    QTreeWidget::mousePressEvent(event);
}

void BookmarkTree::mouseReleaseEvent(QMouseEvent *event)
{
    if (m_swallowRelease) {
        m_swallowRelease = false;
        return;
    }
    QTreeWidget::mouseReleaseEvent(event);
}

void BookmarkTree::leaveEvent(QEvent *event)
{
    QTreeWidget::leaveEvent(event);
    clearHover();
}

QSize BookmarkDelegate::sizeHint(const QStyleOptionViewItem &option, const QModelIndex &) const
{
    const QFontMetrics fm(option.font);
    const QFontMetrics sfm(smallFont(option.font));
    return QSize(0, kPadY + fm.height() + kGap + sfm.height() + kPadY);
}

void BookmarkDelegate::paint(QPainter *p, const QStyleOptionViewItem &option, const QModelIndex &index) const
{
    p->save();

    const SemanticColors colors = ThemeManager::instance().colors();
    const QColor text = option.palette.color(QPalette::Text);
    const QColor muted = option.palette.color(QPalette::PlaceholderText);

    QStyleOptionViewItem opt(option);
    initStyleOption(&opt, index);

    const QRect row = opt.rect;

    // Row background (hover / selected)
    opt.rect = row;
    QApplication::style()->drawPrimitive(QStyle::PE_PanelItemViewItem, &opt, p, opt.widget);
    if (opt.state & QStyle::State_Selected)
        p->fillRect(QRect(row.left(), row.top(), 2, row.height()), colors.accent);

    const QFont font = opt.font;
    const QFont small = smallFont(font);
    const QFontMetrics fm(font);
    const QFontMetrics sfm(small);
    const int left = row.left() + kPadX;
    const int right = row.right() - kPadX + 2;
    const int y1 = row.top() + kPadY;
    const int y2 = y1 + fm.height() + kGap;

    // Method badge
    QFont bold = font;
    bold.setBold(true);
    const QString method = index.data(BmMethod).toString();
    const int methodW = fm.horizontalAdvance(QStringLiteral("DELETE")) + 8;
    p->setFont(bold);
    p->setPen(methodColor(method));
    p->drawText(QRect(left, y1, methodW, fm.height()), Qt::AlignLeft | Qt::AlignVCenter, method);

    // Title (Description or URL)
    const int textX = left + methodW + 4;
    const QString desc = index.data(BmDescription).toString();
    const QString url = index.data(BmUrl).toString();
    const QString title = desc.isEmpty() ? url : desc;

    const auto *tree = qobject_cast<const BookmarkTree *>(opt.widget);
    const bool hovered = tree && tree->hoverIndex() == index;
    const int titleW = qMax(0, right - textX - (hovered ? 52 : 0));

    p->setFont(desc.isEmpty() ? font : bold);
    p->setPen(text);
    p->drawText(QRect(textX, y1, titleW, fm.height()), Qt::AlignLeft | Qt::AlignVCenter,
                fm.elidedText(title, Qt::ElideRight, titleW));

    // Meta line (URL + time)
    const int metaW = qMax(0, right - textX - (hovered ? 52 : 0));
    p->setFont(small);
    p->setPen(muted);
    p->drawText(QRect(textX, y2, metaW, sfm.height()), Qt::AlignLeft | Qt::AlignVCenter,
                sfm.elidedText(index.data(BmMeta).toString(), Qt::ElideRight, metaW));

    // Action buttons on hovered row
    if (hovered) {
        p->setRenderHint(QPainter::Antialiasing, true);

        // Edit button (pencil)
        const QRect eBox = BookmarkTree::editButtonRect(row);
        const bool onEdit = tree->hoverOnEdit();
        if (onEdit) {
            QColor fill = text;
            fill.setAlpha(36);
            p->setPen(Qt::NoPen);
            p->setBrush(fill);
            p->drawRoundedRect(eBox, 4, 4);
        }
        QPen ePen(onEdit ? text : muted, 1.4);
        ePen.setCapStyle(Qt::RoundCap);
        p->setPen(ePen);
        const QPointF ec = eBox.center() + QPointF(0.5, 0.5);
        p->drawLine(QPointF(ec.x() - 3.5, ec.y() + 3.5), QPointF(ec.x() + 2.5, ec.y() - 2.5));
        p->drawLine(QPointF(ec.x() - 4.5, ec.y() + 4.5), QPointF(ec.x() - 2.0, ec.y() + 4.5));
        p->drawLine(QPointF(ec.x() - 4.5, ec.y() + 4.5), QPointF(ec.x() - 4.5, ec.y() + 2.0));
        p->drawLine(QPointF(ec.x() + 1.5, ec.y() - 3.5), QPointF(ec.x() + 3.5, ec.y() - 1.5));

        // Remove button ('x')
        const QRect rBox = BookmarkTree::removeButtonRect(row);
        const bool onRemove = tree->hoverOnRemove();
        if (onRemove) {
            QColor fill = text;
            fill.setAlpha(36);
            p->setPen(Qt::NoPen);
            p->setBrush(fill);
            p->drawRoundedRect(rBox, 4, 4);
        }
        QPen rPen(onRemove ? text : muted, 1.4);
        rPen.setCapStyle(Qt::RoundCap);
        p->setPen(rPen);
        const QPointF rc = rBox.center() + QPointF(0.5, 0.5);
        const qreal d = 3.5;
        p->drawLine(QPointF(rc.x() - d, rc.y() - d), QPointF(rc.x() + d, rc.y() + d));
        p->drawLine(QPointF(rc.x() - d, rc.y() + d), QPointF(rc.x() + d, rc.y() - d));
    }

    p->restore();
}
