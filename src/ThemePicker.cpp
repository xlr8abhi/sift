#include "AppFont.h"
#include "ResponseWidgets.h"
#include "ThemePicker.h"
#include <QTimer>

#include <QApplication>
#include <QButtonGroup>
#include <QFontDatabase>
#include <QFrame>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QStyledItemDelegate>
#include <QStyleOptionToolButton>
#include <QToolButton>
#include <QVBoxLayout>
#include <QWindow>
#include <cmath>

namespace {

class IconChip : public QToolButton
{
public:
    enum class Glyph { Moon, Sun };

    explicit IconChip(Glyph glyph, const QString &label, QWidget *parent = nullptr)
        : QToolButton(parent)
        , m_glyph(glyph)
        , m_label(label)
    {
        setObjectName("chip");
        setText(label);
        setCheckable(true);
        setFocusPolicy(Qt::NoFocus);
    }

    QSize sizeHint() const override
    {
        const QSize base = QToolButton::sizeHint();
        return QSize(base.width() + 18, base.height());
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QStyleOptionToolButton opt;
        initStyleOption(&opt);
        opt.text.clear();
        QPainter p(this);
        style()->drawPrimitive(QStyle::PE_PanelButtonTool, &opt, &p, this);

        p.setRenderHint(QPainter::Antialiasing, true);
        const QColor ink = isChecked()  ? ThemeManager::instance().colors().accent
                         : underMouse() ? palette().color(QPalette::Text)
                                        : palette().color(QPalette::PlaceholderText);
        p.setPen(QPen(ink, 1.35, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.setBrush(Qt::NoBrush);

        const int textW = fontMetrics().horizontalAdvance(m_label);
        const int iconW = 12;
        const int gap = 5;
        const int startX = (width() - (iconW + gap + textW)) / 2;
        const qreal cx = startX + iconW / 2.0;
        const qreal cy = height() / 2.0;

        if (m_glyph == Glyph::Moon) {
            QPainterPath moon;
            moon.moveTo(cx + 1.2, cy - 4.5);
            moon.arcTo(QRectF(cx - 4.8, cy - 4.8, 9.6, 9.6), 75, 210);
            moon.arcTo(QRectF(cx - 1.8, cy - 5.2, 8.2, 8.2), 255, -145);
            moon.closeSubpath();
            p.drawPath(moon);
        } else {
            p.drawEllipse(QPointF(cx, cy), 2.5, 2.5);
            for (int i = 0; i < 8; ++i) {
                const qreal a = i * M_PI / 4.0;
                p.drawLine(QPointF(cx + std::cos(a) * 4.0, cy + std::sin(a) * 4.0),
                           QPointF(cx + std::cos(a) * 5.4, cy + std::sin(a) * 5.4));
            }
        }

        p.setPen(ink);
        p.drawText(QRect(startX + iconW + gap, 0, textW + 2, height()), Qt::AlignVCenter | Qt::AlignLeft, m_label);
    }

private:
    Glyph m_glyph;
    QString m_label;
};

class SwatchDelegate : public QStyledItemDelegate
{
public:
    using QStyledItemDelegate::QStyledItemDelegate;

    QSize sizeHint(const QStyleOptionViewItem &, const QModelIndex &) const override
    {
        return {0, 36};
    }

    void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override
    {
        const auto &themes = ThemeManager::instance().all();
        const int i = index.data(Qt::UserRole).toInt();
        if (i < 0 || i >= themes.size())
            return;
        const Theme &theme = themes.at(i);
        const bool selected = option.state & QStyle::State_Selected;
        const bool hovered = option.state & QStyle::State_MouseOver;
        const bool isOriginal = index.data(Qt::UserRole + 1).toBool();

        painter->save();
        painter->setRenderHint(QPainter::Antialiasing);

        // Rounded row highlight (selected / hovered) instead of harsh full-bleed dividers
        const QRectF bgRect = QRectF(option.rect).adjusted(6, 2, -6, -2);
        if (selected || hovered) {
            QColor wash = option.palette.color(selected ? QPalette::Highlight : QPalette::Text);
            wash.setAlpha(selected ? 46 : 18);
            painter->setPen(Qt::NoPen);
            painter->setBrush(wash);
            painter->drawRoundedRect(bgRect, 6, 6);
        }
        if (selected) {
            painter->setPen(Qt::NoPen);
            painter->setBrush(option.palette.color(QPalette::Highlight));
            painter->drawRoundedRect(QRectF(bgRect.left() + 2, bgRect.top() + 6, 2.5, bgRect.height() - 12), 1.25, 1.25);
        }

        const QRect r = option.rect.adjusted(16, 0, -14, 0);

        // Swatches on the right
        const QStringList keys = {"black", "one_bg3", "grey", "light_grey", "red",
                                  "orange", "yellow", "green", "blue", "purple"};
        const int size = 11;
        const int gap = 6;
        const int swatchesW = keys.size() * size + (keys.size() - 1) * gap;
        int sx = r.right() - swatchesW;
        const int sy = r.center().y() - size / 2;

        QColor swatchBorder = option.palette.color(QPalette::Text);
        swatchBorder.setAlpha(45);
        painter->setPen(QPen(swatchBorder, 1));
        for (int k = 0; k < keys.size(); ++k) {
            painter->setBrush(theme.color(keys.at(k), QColor(Qt::transparent)));
            painter->drawRoundedRect(QRect(sx + k * (size + gap), sy, size, size), 3, 3);
        }

        // Optional pill before swatches: "active"
        int rightLimit = sx - 12;
        if (isOriginal) {
            const QString text = QObject::tr("active");
            QFont pf = option.font;
            pf.setPointSizeF(qMax(7.5, pf.pointSizeF() - 1.5));
            const QFontMetrics pfm(pf);
            const int pw = pfm.horizontalAdvance(text) + 12;
            const int ph = pfm.height() + 4;
            const QRectF pill(rightLimit - pw, r.center().y() - ph / 2.0, pw, ph);
            QColor accent = option.palette.color(QPalette::Highlight);
            QColor bg = accent;
            bg.setAlpha(42);
            painter->setPen(Qt::NoPen);
            painter->setBrush(bg);
            painter->drawRoundedRect(pill, 4, 4);
            painter->setFont(pf);
            painter->setPen(accent);
            painter->drawText(pill, Qt::AlignCenter, text);
            rightLimit = int(pill.left()) - 6;
        }

        // Theme name (elided cleanly so it never touches badges or swatches)
        QFont font = AppFont::mono();
        font.setBold(selected || isOriginal);
        painter->setFont(font);
        painter->setPen(option.palette.color(QPalette::Text));
        const int nameW = qMax(40, rightLimit - r.left());
        const QString elided = QFontMetrics(font).elidedText(theme.name, Qt::ElideRight, nameW);
        painter->drawText(QRect(r.left(), r.top(), nameW, r.height()), Qt::AlignVCenter | Qt::AlignLeft, elided);

        painter->restore();
    }
};

} // namespace

ThemePicker::ThemePicker(QWidget *parent)
    : QDialog(parent, Qt::Popup | Qt::FramelessWindowHint)
    , m_original(ThemeManager::instance().current())
{
    setModal(true);
    setAttribute(Qt::WA_DeleteOnClose, false);
    setAttribute(Qt::WA_TranslucentBackground);
    resize(540, 420);

    m_search = new QLineEdit;
    m_search->setObjectName("filter");
    m_search->setPlaceholderText(tr("Search themes…"));
    m_search->setClearButtonEnabled(true);
    m_search->setFont(AppFont::mono());
    m_search->installEventFilter(this);

    m_count = new QLabel;
    m_count->setObjectName("meta");
    m_count->setFont(AppFont::mono());
    m_count->setAlignment(Qt::AlignCenter);
    m_count->setStyleSheet(
        "QLabel#meta { background: palette(alternate-base); border: 1px solid palette(mid); "
        "border-radius: 6px; padding: 4px 10px; }");

    m_chips = new QButtonGroup(this);
    m_chips->setExclusive(true);
    auto *chipRow = new QHBoxLayout;
    chipRow->setContentsMargins(14, 2, 14, 10);
    chipRow->setSpacing(6);
    auto *allChip = new QToolButton;
    allChip->setObjectName("chip");
    allChip->setText(tr("All"));
    allChip->setToolTip(tr("All themes"));
    allChip->setCheckable(true);
    allChip->setChecked(true);
    allChip->setFocusPolicy(Qt::NoFocus);

    auto *darkChip = new IconChip(IconChip::Glyph::Moon, tr("Dark"));
    darkChip->setToolTip(tr("Dark themes"));

    auto *lightChip = new IconChip(IconChip::Glyph::Sun, tr("Light"));
    lightChip->setToolTip(tr("Light themes"));

    m_chips->addButton(allChip, 0);
    m_chips->addButton(darkChip, 1);
    m_chips->addButton(lightChip, 2);
    chipRow->addWidget(allChip);
    chipRow->addWidget(darkChip);
    chipRow->addWidget(lightChip);
    chipRow->addStretch(1);
    connect(m_chips, &QButtonGroup::idClicked, this, [this](int id) {
        m_filter = id;
        refill();
        m_search->setFocus();
    });

    m_list = new QListWidget;
    m_list->setFrameShape(QFrame::NoFrame);
    m_list->setItemDelegate(new SwatchDelegate(m_list));
    m_list->setFocusPolicy(Qt::NoFocus);
    m_list->setMouseTracking(true);
    m_list->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    m_list->setStyleSheet("QListWidget { background: transparent; }");
    m_list->viewport()->setAutoFillBackground(false);
    new KineticScroll(m_list);

    auto *hint = new QLabel(tr("↑↓ preview  ·  Enter apply  ·  Tab filter  ·  Esc cancel"));
    hint->setObjectName("meta");

    auto *searchRow = new QHBoxLayout;
    searchRow->setContentsMargins(14, 12, 14, 10);
    searchRow->setSpacing(10);
    searchRow->addWidget(m_search, 1);
    searchRow->addWidget(m_count);

    auto makeDivider = [] {
        auto *div = new QFrame;
        div->setFrameShape(QFrame::HLine);
        div->setFixedHeight(1);
        div->setStyleSheet("background: palette(mid); border: none;");
        return div;
    };

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(1, 1, 1, 1);
    layout->setSpacing(0);
    layout->addLayout(searchRow);
    layout->addLayout(chipRow);
    layout->addWidget(makeDivider());
    layout->addWidget(m_list, 1);
    layout->addWidget(makeDivider());
    auto *hintRow = new QHBoxLayout;
    hintRow->setContentsMargins(14, 7, 14, 7);
    hintRow->addWidget(hint);
    layout->addLayout(hintRow);

    m_previewTimer = new QTimer(this);
    m_previewTimer->setSingleShot(true);
    m_previewTimer->setInterval(90);
    connect(m_previewTimer, &QTimer::timeout, this, [this] {
        if (m_pending >= 0)
            ThemeManager::instance().apply(ThemeManager::instance().all().at(m_pending));
    });
    connect(m_search, &QLineEdit::textChanged, this, &ThemePicker::refill);
    connect(m_list, &QListWidget::currentRowChanged, this, [this](int row) {
        if (row < 0)
            return;
        const int i = m_list->item(row)->data(Qt::UserRole).toInt();
        // Applying a theme restyles every widget, so wait for a pause in typing / arrow keys.
        m_pending = i;
        m_previewTimer->start();
        m_count->setText(QString("%1 / %2").arg(row + 1).arg(m_list->count()));
    });
    connect(m_list, &QListWidget::itemClicked, this, [this] { accept(); });

    refill();
    m_search->setFocus();
    qApp->installEventFilter(this);

    if (parent)
        move(parent->mapToGlobal(parent->rect().center()) - rect().center());
}

void ThemePicker::refill()
{
    const auto &themes = ThemeManager::instance().all();
    const QString needle = m_search->text().trimmed().toLower();

    const bool blocked = m_list->blockSignals(true);
    m_list->clear();
    int currentRow = -1;
    for (int i = 0; i < themes.size(); ++i) {
        const Theme &theme = themes.at(i);
        if (m_filter == 1 && !theme.dark)
            continue;
        if (m_filter == 2 && theme.dark)
            continue;
        if (!needle.isEmpty() && !theme.name.toLower().contains(needle))
            continue;
        auto *item = new QListWidgetItem;
        item->setData(Qt::UserRole, i);
        item->setData(Qt::UserRole + 1, theme.name == m_original.name);
        m_list->addItem(item);
        if (theme.name == m_original.name)
            currentRow = m_list->count() - 1;
    }
    m_list->blockSignals(blocked);

    if (m_list->count() == 0) {
        m_count->setText(tr("0 / 0"));
        return;
    }
    m_list->setCurrentRow(needle.isEmpty() && currentRow >= 0 ? currentRow : 0);
    m_count->setText(QString("%1 / %2").arg(m_list->currentRow() + 1).arg(m_list->count()));
}

void ThemePicker::step(int delta)
{
    const int n = m_list->count();
    if (n == 0)
        return;
    m_list->setCurrentRow((m_list->currentRow() + delta + n) % n);
}

bool ThemePicker::eventFilter(QObject *watched, QEvent *event)
{
    if (event->type() == QEvent::MouseButtonPress && isVisible() && QApplication::activeModalWidget() == this) {
        auto *me = static_cast<QMouseEvent *>(event);
        if (me->button() == Qt::LeftButton) {
            auto *w = qobject_cast<QWidget *>(watched);
            auto *win = qobject_cast<QWindow *>(watched);
            const bool inside = (w && w->window() == this) || (win && win == windowHandle());
            if (!inside) {
                reject();
                return true;
            }
        }
    }

    if (watched == m_search && event->type() == QEvent::KeyPress) {
        const int key = static_cast<QKeyEvent *>(event)->key();
        switch (key) {
        case Qt::Key_Return:
        case Qt::Key_Enter:
            accept();
            return true;
        case Qt::Key_Down:
            step(1);
            return true;
        case Qt::Key_Up:
            step(-1);
            return true;
        case Qt::Key_PageDown:
            step(6);
            return true;
        case Qt::Key_PageUp:
            step(-6);
            return true;
        case Qt::Key_Tab:
            m_filter = (m_filter + 1) % 3;
            if (auto *btn = m_chips->button(m_filter))
                btn->setChecked(true);
            refill();
            return true;
        default:
            break;
        }
    }
    return QDialog::eventFilter(watched, event);
}

void ThemePicker::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    const QRectF bounds = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
    painter.setBrush(palette().color(QPalette::Window));
    painter.setPen(QPen(palette().color(QPalette::Mid), 1));
    painter.drawRoundedRect(bounds, 10, 10);
}

void ThemePicker::hideEvent(QHideEvent *event)
{
    if (!m_committed) {
        m_previewTimer->stop();
        ThemeManager::instance().apply(m_original);
    }
    QDialog::hideEvent(event);
}

void ThemePicker::accept()
{
    m_committed = true;
    m_previewTimer->stop();
    const auto *item = m_list->currentItem();
    if (item) {
        const int i = item->data(Qt::UserRole).toInt();
        ThemeManager::instance().commit(ThemeManager::instance().all().at(i));
    } else {
        ThemeManager::instance().apply(m_original);
    }
    QDialog::accept();
}

void ThemePicker::reject()
{
    m_previewTimer->stop();
    ThemeManager::instance().apply(m_original);
    QDialog::reject();
}
