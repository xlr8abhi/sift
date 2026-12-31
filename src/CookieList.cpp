#include "CookieList.h"
#include "AppFont.h"
#include "Theme.h"

#include <QApplication>
#include <QFontMetrics>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>

namespace {

constexpr int kPadX = 10;
constexpr int kChildIndent = 20;
constexpr int kPadY = 4;
constexpr int kGap = 1;
constexpr int kGroupH = 28;

QFont smallFont(QFont font)
{
    if (font.pointSizeF() > 0)
        font.setPointSizeF(qMax(7.0, font.pointSizeF() * 0.85));
    return font;
}

} // namespace

CookieTree::CookieTree(QWidget *parent)
    : QTreeWidget(parent)
{
    viewport()->setMouseTracking(true);
    setUniformRowHeights(false);
    setIndentation(0);
    setItemsExpandable(true);
    setExpandsOnDoubleClick(false);
}

QRect CookieTree::removeButtonRect(const QRect &itemRect)
{
    return QRect(itemRect.right() - 24, itemRect.center().y() - 9, 18, 18);
}

QRect CookieTree::editButtonRect(const QRect &itemRect)
{
    return QRect(itemRect.right() - 45, itemRect.center().y() - 9, 18, 18);
}

QRect CookieTree::clearSiteButtonRect(const QRect &itemRect)
{
    return QRect(itemRect.right() - 24, itemRect.center().y() - 9, 18, 18);
}

bool CookieTree::onRemoveButton(const QPoint &pos, QModelIndex *index) const
{
    const QModelIndex idx = indexAt(pos);
    if (index)
        *index = idx;
    return idx.isValid() && !idx.data(CkIsGroup).toBool()
           && removeButtonRect(visualRect(idx)).contains(pos);
}

bool CookieTree::onEditButton(const QPoint &pos, QModelIndex *index) const
{
    const QModelIndex idx = indexAt(pos);
    if (index)
        *index = idx;
    return idx.isValid() && !idx.data(CkIsGroup).toBool()
           && editButtonRect(visualRect(idx)).contains(pos);
}

bool CookieTree::onClearSiteButton(const QPoint &pos, QModelIndex *index) const
{
    const QModelIndex idx = indexAt(pos);
    if (index)
        *index = idx;
    return idx.isValid() && idx.data(CkIsGroup).toBool()
           && clearSiteButtonRect(visualRect(idx)).contains(pos);
}

void CookieTree::clearHover()
{
    if (m_hover.isValid() || m_hoverRemove || m_hoverEdit || m_hoverClearSite) {
        m_hover = QModelIndex();
        m_hoverRemove = false;
        m_hoverEdit = false;
        m_hoverClearSite = false;
        viewport()->unsetCursor();
        viewport()->update();
    }
}

void CookieTree::keyPressEvent(QKeyEvent *event)
{
    QTreeWidgetItem *cur = currentItem();
    if ((event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter) && cur && !cur->isHidden()) {
        if (cur->data(0, CkIsGroup).toBool()) {
            const bool expand = !cur->isExpanded();
            cur->setExpanded(expand);
            emit siteToggled(cur->data(0, CkSite).toString(), !expand);
        } else {
            emit enterPressed(cur);
        }
        return;
    }
    QTreeWidget::keyPressEvent(event);
}

void CookieTree::mouseMoveEvent(QMouseEvent *event)
{
    QTreeWidget::mouseMoveEvent(event);
    QModelIndex idx;
    const QPoint pos = event->position().toPoint();
    const bool remove = onRemoveButton(pos, &idx);
    const bool edit = onEditButton(pos, &idx);
    const bool clearSite = onClearSiteButton(pos, &idx);
    const bool overGroup = idx.isValid() && idx.data(CkIsGroup).toBool();
    if (idx != QModelIndex(m_hover) || remove != m_hoverRemove
        || edit != m_hoverEdit || clearSite != m_hoverClearSite) {
        m_hover = idx;
        m_hoverRemove = remove;
        m_hoverEdit = edit;
        m_hoverClearSite = clearSite;
        viewport()->setCursor((remove || edit || clearSite || overGroup) ? Qt::PointingHandCursor : Qt::ArrowCursor);
        viewport()->update();
    }
}

void CookieTree::mousePressEvent(QMouseEvent *event)
{
    QModelIndex idx;
    const QPoint pos = event->position().toPoint();
    if (event->button() == Qt::LeftButton) {
        if (onClearSiteButton(pos, &idx)) {
            m_swallowRelease = true;
            emit clearSiteRequested(idx.data(CkSite).toString());
            return;
        }
        if (onRemoveButton(pos, &idx)) {
            m_swallowRelease = true;
            emit removeRequested(idx.data(CkName).toString(),
                                 idx.data(CkDomain).toString(),
                                 idx.data(CkPath).toString());
            return;
        }
        if (onEditButton(pos, &idx)) {
            m_swallowRelease = true;
            emit editRequested(idx.data(CkName).toString(),
                               idx.data(CkDomain).toString(),
                               idx.data(CkPath).toString());
            return;
        }
        idx = indexAt(pos);
        if (idx.isValid() && idx.data(CkIsGroup).toBool()) {
            m_swallowRelease = true;
            if (QTreeWidgetItem *item = itemFromIndex(idx)) {
                const bool expand = !item->isExpanded();
                item->setExpanded(expand);
                emit siteToggled(item->data(0, CkSite).toString(), !expand);
                viewport()->update();
            }
            return;
        }
    }
    QTreeWidget::mousePressEvent(event);
}

void CookieTree::mouseReleaseEvent(QMouseEvent *event)
{
    if (m_swallowRelease) {
        m_swallowRelease = false;
        return;
    }
    QTreeWidget::mouseReleaseEvent(event);
}

void CookieTree::leaveEvent(QEvent *event)
{
    QTreeWidget::leaveEvent(event);
    clearHover();
}

QSize CookieDelegate::sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const
{
    if (index.data(CkIsGroup).toBool())
        return QSize(0, kGroupH);

    const QFontMetrics fm(AppFont::mono());
    const QFontMetrics sfm(smallFont(option.font));
    return QSize(0, kPadY + fm.height() + kGap + sfm.height() + kPadY);
}

void CookieDelegate::paint(QPainter *p, const QStyleOptionViewItem &option, const QModelIndex &index) const
{
    p->save();

    const SemanticColors colors = ThemeManager::instance().colors();
    const QColor text = option.palette.color(QPalette::Text);
    const QColor muted = option.palette.color(QPalette::PlaceholderText);
    const QColor border = option.palette.color(QPalette::Mid);

    QStyleOptionViewItem opt(option);
    initStyleOption(&opt, index);

    const auto *ckTree = qobject_cast<const CookieTree *>(opt.widget);
    const bool hovered = ckTree && ckTree->hoverIndex() == index;
    const QRect row = opt.rect;

    if (index.data(CkIsGroup).toBool()) {
        // Group header row
        if (hovered) {
            QColor wash = text;
            wash.setAlpha(18);
            p->fillRect(row, wash);
        }

        // Subtle separator above non-first groups
        if (index.row() > 0) {
            p->setPen(border);
            p->drawLine(row.left() + kPadX, row.top(), row.right() - kPadX, row.top());
        }

        const bool expanded = ckTree && ckTree->isExpanded(index);
        const bool activeSite = index.data(CkActiveSite).toBool();

        // Chevron
        p->setRenderHint(QPainter::Antialiasing, true);
        p->setPen(QPen(activeSite ? colors.accent : muted, 1.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        const qreal cx = row.left() + kPadX + 4;
        const qreal cy = row.center().y() + 0.5;
        QPainterPath chev;
        if (expanded) {
            chev.moveTo(cx - 3.5, cy - 1.5);
            chev.lineTo(cx, cy + 2.0);
            chev.lineTo(cx + 3.5, cy - 1.5);
        } else {
            chev.moveTo(cx - 1.5, cy - 3.5);
            chev.lineTo(cx + 2.0, cy);
            chev.lineTo(cx - 1.5, cy + 3.5);
        }
        p->drawPath(chev);

        // Site name + optional active dot
        int nameX = row.left() + kPadX + 14;
        if (activeSite) {
            p->setPen(Qt::NoPen);
            p->setBrush(colors.accent);
            p->drawEllipse(QPointF(nameX + 2.5, cy), 2.5, 2.5);
            nameX += 10;
        }

        QFont gf = opt.font;
        gf.setBold(true);
        const QFontMetrics gfm(gf);
        const QString site = index.data(CkSite).toString();
        const int count = index.data(CkGroupCount).toInt();
        const QString countText = QString::number(count);
        const QFont small = smallFont(opt.font);
        const QFontMetrics sfm(small);
        const int countW = sfm.horizontalAdvance(countText);
        const int rightReserve = hovered ? 30 : 8;
        const int countX = row.right() - rightReserve - countW;
        const int nameW = qMax(0, countX - nameX - 8);

        p->setFont(gf);
        p->setPen(activeSite ? text : muted.lighter(115));
        p->drawText(QRect(nameX, row.top(), nameW, row.height()), Qt::AlignLeft | Qt::AlignVCenter,
                    gfm.elidedText(site, Qt::ElideRight, nameW));

        // Count
        p->setFont(small);
        p->setPen(muted);
        p->drawText(QRect(countX, row.top(), countW, row.height()), Qt::AlignRight | Qt::AlignVCenter, countText);

        // Hover clear-site button ('x')
        if (hovered) {
            const QRect cBox = CookieTree::clearSiteButtonRect(row);
            const bool onClear = ckTree->hoverOnClearSite();
            if (onClear) {
                QColor fill = text;
                fill.setAlpha(36);
                p->setPen(Qt::NoPen);
                p->setBrush(fill);
                p->drawRoundedRect(cBox, 4, 4);
            }
            QPen rPen(onClear ? text : muted, 1.4);
            rPen.setCapStyle(Qt::RoundCap);
            p->setPen(rPen);
            const QPointF rc = cBox.center() + QPointF(0.5, 0.5);
            const qreal d = 3.2;
            p->drawLine(QPointF(rc.x() - d, rc.y() - d), QPointF(rc.x() + d, rc.y() + d));
            p->drawLine(QPointF(rc.x() - d, rc.y() + d), QPointF(rc.x() + d, rc.y() - d));
        }

        p->restore();
        return;
    }

    // Child cookie row
    opt.rect = row;
    QApplication::style()->drawPrimitive(QStyle::PE_PanelItemViewItem, &opt, p, opt.widget);
    if (opt.state & QStyle::State_Selected)
        p->fillRect(QRect(row.left(), row.top(), 2, row.height()), colors.accent);

    const QFont mono = AppFont::mono();
    const QFont small = smallFont(opt.font);
    const QFontMetrics fm(mono);
    const QFontMetrics sfm(small);

    const int left = row.left() + kChildIndent;
    const int right = row.right() - kPadX + 2;
    const int y1 = row.top() + kPadY;
    const int y2 = y1 + fm.height() + kGap;
    const int availW = qMax(0, right - left - (hovered ? 48 : 0));

    // Line 1: bold name + muted value
    QFont nameFont = mono;
    nameFont.setBold(true);
    const QFontMetrics nfm(nameFont);
    const QString name = index.data(CkName).toString();
    const QString value = index.data(CkValue).toString();
    const int nameW = qMin(availW, nfm.horizontalAdvance(name));

    p->setFont(nameFont);
    p->setPen(text);
    p->drawText(QRect(left, y1, availW, fm.height()), Qt::AlignLeft | Qt::AlignVCenter,
                nfm.elidedText(name, Qt::ElideRight, availW));

    const int valX = left + nameW + 6;
    const int valW = availW - nameW - 6;
    if (valW > 20 && !value.isEmpty()) {
        p->setFont(mono);
        p->setPen(muted);
        p->drawText(QRect(valX, y1, valW, fm.height()), Qt::AlignLeft | Qt::AlignVCenter,
                    fm.elidedText(value, Qt::ElideRight, valW));
    }

    // Line 2: compact meta
    p->setFont(small);
    p->setPen(muted);
    p->drawText(QRect(left, y2, availW, sfm.height()), Qt::AlignLeft | Qt::AlignVCenter,
                sfm.elidedText(index.data(CkMeta).toString(), Qt::ElideRight, availW));

    // Hover action buttons
    if (hovered) {
        p->setRenderHint(QPainter::Antialiasing, true);

        const QRect eBox = CookieTree::editButtonRect(row);
        const bool onEdit = ckTree->hoverOnEdit();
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

        const QRect rBox = CookieTree::removeButtonRect(row);
        const bool onRemove = ckTree->hoverOnRemove();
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
        const qreal d = 3.2;
        p->drawLine(QPointF(rc.x() - d, rc.y() - d), QPointF(rc.x() + d, rc.y() + d));
        p->drawLine(QPointF(rc.x() - d, rc.y() + d), QPointF(rc.x() + d, rc.y() - d));
    }

    p->restore();
}
