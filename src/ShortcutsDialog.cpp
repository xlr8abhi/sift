#include "ShortcutsDialog.h"
#include "AppFont.h"
#include "ResponseWidgets.h"

#include <QApplication>
#include <QEventLoop>
#include <QFrame>
#include <QGraphicsBlurEffect>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QMainWindow>
#include <QMouseEvent>
#include <QPainter>
#include <QScrollArea>
#include <QVBoxLayout>
#include <QWindow>

namespace {

struct ShortcutEntry
{
    const char *label;
    const char *keys;
};

struct ShortcutGroup
{
    const char *title;
    int column; // 0 = left, 1 = right
    QList<ShortcutEntry> entries;
};

QWidget *makeKeyPill(const QString &text, QWidget *parent)
{
    auto *pill = new QLabel(text, parent);
    pill->setFont(AppFont::mono());
    pill->setStyleSheet(
        "QLabel { background: palette(alternate-base); border: 1px solid palette(mid); "
        "border-radius: 5px; padding: 2px 7px; }");
    return pill;
}

} // namespace

ShortcutsDialog::ShortcutsDialog(QWidget *parent)
    : QDialog(parent, Qt::Dialog | Qt::FramelessWindowHint)
{
    setWindowModality(Qt::NonModal);
    setAttribute(Qt::WA_TranslucentBackground);
    resize(740, 510);

    auto *title = new QLabel(tr("Keyboard shortcuts"), this);
    QFont tf = font();
    tf.setBold(true);
    tf.setPointSizeF(tf.pointSizeF() + 2);
    title->setFont(tf);

    auto *escHint = new QLabel(tr("Esc / F1 to close"), this);
    escHint->setObjectName("meta");

    auto *titleRow = new QHBoxLayout;
    titleRow->setContentsMargins(16, 14, 16, 8);
    titleRow->addWidget(title);
    titleRow->addStretch(1);
    titleRow->addWidget(escHint);

    m_search = new QLineEdit(this);
    m_search->setObjectName("filter");
    m_search->setPlaceholderText(tr("Filter shortcuts…"));
    m_search->setClearButtonEnabled(true);
    m_search->setFont(AppFont::mono());
    m_search->installEventFilter(this);

    auto *searchRow = new QHBoxLayout;
    searchRow->setContentsMargins(16, 0, 16, 10);
    searchRow->addWidget(m_search);

    auto makeDivider = [this] {
        auto *div = new QFrame(this);
        div->setFrameShape(QFrame::HLine);
        div->setFixedHeight(1);
        div->setStyleSheet("background: palette(mid); border: none;");
        return div;
    };

    auto *content = new QWidget;
    content->setAttribute(Qt::WA_NoSystemBackground);
    auto *colsLayout = new QHBoxLayout(content);
    colsLayout->setContentsMargins(16, 12, 16, 14);
    colsLayout->setSpacing(24);

    auto *leftCol = new QVBoxLayout;
    leftCol->setSpacing(14);
    auto *rightCol = new QVBoxLayout;
    rightCol->setSpacing(14);
    colsLayout->addLayout(leftCol, 1);
    colsLayout->addLayout(rightCol, 1);

    const QList<ShortcutGroup> groups = {
        {QT_TR_NOOP("REQUESTS & TABS"), 0, {
            {QT_TR_NOOP("Send request"), "Ctrl+Enter"},
            {QT_TR_NOOP("Focus URL bar"), "Ctrl+L"},
            {QT_TR_NOOP("New / close tab"), "Ctrl+T  /  Ctrl+W"},
            {QT_TR_NOOP("Next / previous tab"), "Ctrl+Tab  /  Ctrl+Shift+Tab"},
            {QT_TR_NOOP("Request tabs"), "Ctrl+1..4"},
            {QT_TR_NOOP("Copy previewed request"), "C  (in Preview)"},
            {QT_TR_NOOP("Bookmark tab"), "Ctrl+D"},
        }},
        {QT_TR_NOOP("PANELS & WINDOW"), 0, {
            {QT_TR_NOOP("Toggle sidebar"), "Ctrl+B"},
            {QT_TR_NOOP("Toggle history"), "Ctrl+H"},
            {QT_TR_NOOP("Toggle bookmarks"), "Ctrl+Shift+B"},
            {QT_TR_NOOP("Toggle cookies"), "Ctrl+K"},
            {QT_TR_NOOP("Toggle settings"), "Ctrl+,"},
            {QT_TR_NOOP("Zoom request pane"), "Ctrl+Ctrl"},
            {QT_TR_NOOP("Zoom response pane"), "Alt+Alt"},
            {QT_TR_NOOP("Side by side / stacked"), "Ctrl+\\"},
            {QT_TR_NOOP("Theme picker"), "Alt+T"},
            {QT_TR_NOOP("Menu bar in window"), "Ctrl+M"},
            {QT_TR_NOOP("Keyboard shortcuts"), "F1"},
            {QT_TR_NOOP("Quit"), "Ctrl+Q"},
        }},
        {QT_TR_NOOP("RESPONSE & SEARCH"), 1, {
            {QT_TR_NOOP("Response views"), "Alt+1..4"},
            {QT_TR_NOOP("Search in response"), "Ctrl+F"},
            {QT_TR_NOOP("Next / previous match"), "Enter  /  Shift+Enter"},
            {QT_TR_NOOP("Close search / cancel"), "Esc"},
            {QT_TR_NOOP("Save response to disk"), "Ctrl+S"},
            {QT_TR_NOOP("Copy whole response"), "Ctrl+Shift+C"},
            {QT_TR_NOOP("Copy JSON path (cursor)"), "Ctrl+Alt+C"},
            {QT_TR_NOOP("Copy JSON path (line)"), "Ctrl+Click"},
            {QT_TR_NOOP("Copy header value"), "Ctrl+Click"},
            {QT_TR_NOOP("Select text in viewer"), "Shift+Arrows"},
            {QT_TR_NOOP("Wrap lines"), "Alt+Z"},
        }},
        {QT_TR_NOOP("HISTORY & BOOKMARKS"), 1, {
            {QT_TR_NOOP("Open item (replaces blank tab)"), "Enter  /  Click"},
            {QT_TR_NOOP("Open item in new tab"), "Shift+Enter  /  Shift+Click"},
        }},
    };

    for (const auto &g : groups) {
        auto *box = new QWidget;
        auto *boxLayout = new QVBoxLayout(box);
        boxLayout->setContentsMargins(0, 0, 0, 0);
        boxLayout->setSpacing(6);

        auto *head = new QLabel(tr(g.title), box);
        head->setObjectName("sectionLabel");
        boxLayout->addWidget(head);

        GroupItem groupItem;
        groupItem.box = box;

        for (const auto &e : g.entries) {
            auto *row = new QWidget(box);
            auto *rowLayout = new QHBoxLayout(row);
            rowLayout->setContentsMargins(0, 2, 0, 2);
            rowLayout->setSpacing(10);

            auto *desc = new QLabel(tr(e.label), row);
            rowLayout->addWidget(desc, 1);
            rowLayout->addWidget(makeKeyPill(QString::fromUtf8(e.keys), row), 0, Qt::AlignRight);
            boxLayout->addWidget(row);

            groupItem.rows.append({row, (tr(e.label) + " " + QString::fromUtf8(e.keys)).toLower()});
        }

        m_groups.append(groupItem);
        (g.column == 0 ? leftCol : rightCol)->addWidget(box);
    }
    leftCol->addStretch(1);
    rightCol->addStretch(1);

    auto *scroll = new QScrollArea(this);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setWidgetResizable(true);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setStyleSheet("QScrollArea { background: transparent; }");
    scroll->viewport()->setAutoFillBackground(false);
    scroll->setWidget(content);
    new KineticScroll(scroll);

    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(1, 1, 1, 1);
    mainLayout->setSpacing(0);
    mainLayout->addLayout(titleRow);
    mainLayout->addLayout(searchRow);
    mainLayout->addWidget(makeDivider());
    mainLayout->addWidget(scroll, 1);

    connect(m_search, &QLineEdit::textChanged, this, &ShortcutsDialog::applyFilter);
    m_search->setFocus();
    qApp->installEventFilter(this);

    if (parent) {
        QWidget *win = parent->window();
        move(win->mapToGlobal(win->rect().center()) - rect().center());
    }
}

void ShortcutsDialog::applyFilter(const QString &query)
{
    const QString needle = query.trimmed().toLower();
    for (const GroupItem &g : m_groups) {
        int visibleCount = 0;
        for (const RowItem &r : g.rows) {
            const bool show = needle.isEmpty() || r.searchText.contains(needle);
            r.row->setVisible(show);
            if (show)
                ++visibleCount;
        }
        g.box->setVisible(visibleCount > 0);
    }
}

int ShortcutsDialog::exec()
{
    setWindowModality(Qt::NonModal);
    show();
    QEventLoop loop;
    connect(this, &QDialog::finished, &loop, &QEventLoop::quit);
    loop.exec();
    return result();
}

bool ShortcutsDialog::eventFilter(QObject *watched, QEvent *event)
{
    if (event->type() == QEvent::MouseButtonPress && isVisible() && !QApplication::activeModalWidget()) {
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
        if (key == Qt::Key_F1 || key == Qt::Key_Escape) {
            reject();
            return true;
        }
    }
    return QDialog::eventFilter(watched, event);
}

void ShortcutsDialog::showEvent(QShowEvent *event)
{
    if (!m_blurTarget) {
        if (auto *mw = qobject_cast<QMainWindow *>(parentWidget() ? parentWidget()->window() : nullptr))
            m_blurTarget = mw->centralWidget();
        if (m_blurTarget) {
            auto *blur = new QGraphicsBlurEffect(m_blurTarget);
            blur->setBlurRadius(7);
            blur->setBlurHints(QGraphicsBlurEffect::QualityHint);
            m_blurTarget->setGraphicsEffect(blur);
        }
    }
    QDialog::showEvent(event);
}

void ShortcutsDialog::hideEvent(QHideEvent *event)
{
    if (m_blurTarget) {
        m_blurTarget->setGraphicsEffect(nullptr);
        m_blurTarget = nullptr;
    }
    QDialog::hideEvent(event);
}

void ShortcutsDialog::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    const QRectF bounds = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
    painter.setBrush(palette().color(QPalette::Window));
    painter.setPen(QPen(palette().color(QPalette::Mid), 1));
    painter.drawRoundedRect(bounds, 10, 10);
}
