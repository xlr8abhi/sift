#include "BookmarkDialog.h"
#include "Theme.h"
#include "AppFont.h"

#include <QApplication>
#include <QEvent>
#include <QEventLoop>
#include <QFontMetrics>
#include <QFrame>
#include <QGraphicsBlurEffect>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QLineEdit>
#include <QMainWindow>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QPushButton>
#include <QStyle>
#include <QVBoxLayout>
#include <QWindow>

namespace {

QColor withAlpha(QColor c, int alpha)
{
    c.setAlpha(alpha);
    return c;
}

QString rgba(const QColor &c, qreal alpha)
{
    return QString("rgba(%1,%2,%3,%4)").arg(c.red()).arg(c.green()).arg(c.blue()).arg(alpha);
}

// Rounded tile with a bookmark ribbon, tinted with the accent colour.
class BookmarkTile : public QWidget
{
public:
    explicit BookmarkTile(QWidget *parent = nullptr)
        : QWidget(parent)
    {
        setFixedSize(28, 28);
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);
        p.scale(width() / 40.0, height() / 40.0); // draw in a 40x40 design space
        const QColor accent = palette().color(QPalette::Highlight);
        p.setPen(Qt::NoPen);
        p.setBrush(withAlpha(accent, 40));
        p.drawRoundedRect(QRectF(0, 0, 40, 40), 12, 12);

        const qreal l = 13, r = 27, t = 11, b = 29;
        QPainterPath ribbon;
        ribbon.moveTo(l, t + 1.5);
        ribbon.quadTo(l, t, l + 1.5, t);
        ribbon.lineTo(r - 1.5, t);
        ribbon.quadTo(r, t, r, t + 1.5);
        ribbon.lineTo(r, b);
        ribbon.lineTo((l + r) / 2, b - 4);
        ribbon.lineTo(l, b);
        ribbon.closeSubpath();
        p.setPen(QPen(accent, 2.4, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.setBrush(Qt::NoBrush);
        p.drawPath(ribbon);
    }
};

// URL on one line: scheme + host in the muted colour, the path in the normal text colour.
// Too long: the path is elided first, so the host stays readable. The full URL is the tooltip.
class UrlLabel : public QWidget
{
public:
    explicit UrlLabel(const QString &url, QWidget *parent = nullptr)
        : QWidget(parent)
    {
        const int schemeEnd = url.indexOf(QStringLiteral("://"));
        const int hostEnd = url.indexOf(QLatin1Char('/'), schemeEnd >= 0 ? schemeEnd + 3 : 0);
        m_host = hostEnd >= 0 ? url.left(hostEnd) : url;
        m_path = hostEnd >= 0 ? url.mid(hostEnd) : QString();
        setFont(AppFont::mono());
        setToolTip(url);
        setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    }

    QSize sizeHint() const override
    {
        const QFontMetrics fm(font());
        return QSize(fm.horizontalAdvance(m_host + m_path), fm.height() + 4);
    }

    QSize minimumSizeHint() const override { return QSize(0, sizeHint().height()); }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setFont(font());
        const QFontMetrics fm(font());
        const int hostW = fm.horizontalAdvance(m_host);

        p.setPen(palette().color(QPalette::PlaceholderText));
        if (hostW >= width()) {
            p.drawText(rect(), Qt::AlignVCenter | Qt::AlignLeft, fm.elidedText(m_host, Qt::ElideRight, width()));
            return;
        }
        p.drawText(QRect(0, 0, hostW, height()), Qt::AlignVCenter | Qt::AlignLeft, m_host);
        p.setPen(palette().color(QPalette::Text));
        p.drawText(QRect(hostW, 0, width() - hostW, height()), Qt::AlignVCenter | Qt::AlignLeft,
                   fm.elidedText(m_path, Qt::ElideRight, width() - hostW));
    }

private:
    QString m_host;
    QString m_path;
};

QIcon trashIcon(const QColor &color)
{
    QPixmap pm(32, 32);
    pm.fill(Qt::transparent);
    pm.setDevicePixelRatio(2.0); // 16x16 logical pixels
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setPen(QPen(color, 1.4, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.drawLine(QPointF(2.5, 4.5), QPointF(13.5, 4.5));
    p.drawLine(QPointF(6, 4.5), QPointF(6, 3));
    p.drawLine(QPointF(6, 3), QPointF(10, 3));
    p.drawLine(QPointF(10, 3), QPointF(10, 4.5));
    QPainterPath body;
    body.moveTo(4, 4.5);
    body.lineTo(4.8, 13);
    body.lineTo(11.2, 13);
    body.lineTo(12, 4.5);
    p.drawPath(body);
    return QIcon(pm);
}

} // namespace

BookmarkDialog::BookmarkDialog(const QString &method, const QString &url,
                               const QString &currentDesc, bool isExisting,
                               QWidget *parent)
    : QDialog(parent, Qt::Dialog | Qt::FramelessWindowHint)
{
    setWindowTitle(isExisting ? tr("Edit Bookmark") : tr("Bookmark Request"));
    setWindowModality(Qt::NonModal);
    setAttribute(Qt::WA_TranslucentBackground);
    setFixedWidth(480);

    const QColor accent = palette().color(QPalette::Highlight);

    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(17, 17, 17, 17); // 1px border + 16px padding
    mainLayout->setSpacing(14);

    // One compact row: bookmark tile, method badge, URL.
    auto *card = new QFrame(this);
    card->setObjectName("bmCard");
    card->setStyleSheet(
        "QFrame#bmCard { background: palette(alternate-base); border: 1px solid palette(mid); "
        "border-radius: 10px; }");
    auto *cardRow = new QHBoxLayout(card);
    cardRow->setContentsMargins(10, 6, 10, 6);
    cardRow->setSpacing(10);
    cardRow->addWidget(new BookmarkTile(card));

    auto *badge = new QLabel(method, card);
    badge->setFont(AppFont::mono());
    const QColor mc = methodColor(method);
    badge->setStyleSheet(QString("QLabel { color: %1; font-weight: bold; background: %2; padding: 2px 7px; "
                                 "border-radius: 5px; }")
                             .arg(mc.name(), rgba(mc, 0.14)));
    cardRow->addWidget(badge);
    cardRow->addWidget(new UrlLabel(url, card), 1);
    mainLayout->addWidget(card);

    // Label field with the counter inside it.
    m_field = new QFrame(this);
    m_field->setObjectName("bmField");
    m_field->setProperty("focused", false);
    m_field->setFixedHeight(42);
    m_field->setStyleSheet(
        "QFrame#bmField { background: palette(alternate-base); border: 1px solid palette(mid); border-radius: 10px; }"
        "QFrame#bmField[focused=\"true\"] { border-color: palette(highlight); }");
    auto *fieldRow = new QHBoxLayout(m_field);
    fieldRow->setContentsMargins(12, 0, 12, 0);
    fieldRow->setSpacing(10);

    m_descEdit = new QLineEdit(m_field);
    m_descEdit->setMaxLength(50);
    QFont inputFont = font();
    inputFont.setPointSizeF(qMax(11.0, inputFont.pointSizeF() + 2.0));
    m_descEdit->setFont(inputFont);
    m_descEdit->setPlaceholderText(tr("Label"));
    m_descEdit->setText(currentDesc);
    m_descEdit->selectAll();
    m_descEdit->setStyleSheet(
        "QLineEdit, QLineEdit:focus { background: transparent; border: none; padding: 0; }");
    m_descEdit->installEventFilter(this);
    fieldRow->addWidget(m_descEdit, 1);

    auto *charCount = new QLabel(m_field);
    charCount->setObjectName("meta");
    charCount->setFont(AppFont::mono());
    auto updateCounter = [this, charCount, accent] {
        const int n = m_descEdit->text().size();
        charCount->setText(QString("%1 / 50").arg(n));
        // Near the limit the counter takes the accent colour.
        charCount->setStyleSheet(n >= 46 ? QString("QLabel { color: %1; }").arg(accent.name()) : QString());
    };
    updateCounter();
    connect(m_descEdit, &QLineEdit::textChanged, this, updateCounter);
    fieldRow->addWidget(charCount);
    mainLayout->addWidget(m_field);

    // Buttons: Remove (edit mode) on the left, Cancel and the main action on the right.
    auto *buttonRow = new QHBoxLayout;
    buttonRow->setSpacing(10);

    if (isExisting) {
        auto *removeBtn = new QPushButton(tr("Remove"), this);
        removeBtn->setIcon(trashIcon(QColor("#ff8a96")));
        removeBtn->setIconSize(QSize(12, 12));
        removeBtn->setStyleSheet(
            "QPushButton { color: #ff8a96; background: transparent; border: 1px solid rgba(255,107,122,0.35); "
            "border-radius: 8px; padding: 6px 14px; } "
            "QPushButton:hover { background: rgba(255,107,122,0.14); border-color: rgba(255,107,122,0.6); }");
        connect(removeBtn, &QPushButton::clicked, this, [this] {
            m_action = Result::Removed;
            accept();
        });
        buttonRow->addWidget(removeBtn);
    }

    buttonRow->addStretch(1);

    auto *cancelBtn = new QPushButton(tr("Cancel"), this);
    cancelBtn->setObjectName("bmCancel");
    cancelBtn->setStyleSheet("QPushButton#bmCancel { background: transparent; border-radius: 8px; padding: 6px 18px; }");
    connect(cancelBtn, &QPushButton::clicked, this, [this] {
        m_action = Result::Cancelled;
        reject();
    });
    buttonRow->addWidget(cancelBtn);

    auto *saveBtn = new QPushButton((isExisting ? tr("Save") : tr("Bookmark")) + QStringLiteral("  ↵"), this);
    saveBtn->setObjectName("bmPrimary");
    saveBtn->setStyleSheet(
        "QPushButton#bmPrimary { background: palette(highlight); color: palette(highlighted-text); border: none; "
        "border-radius: 8px; padding: 6px 18px; }");
    saveBtn->setDefault(true);
    connect(saveBtn, &QPushButton::clicked, this, [this] {
        m_action = Result::Saved;
        accept();
    });
    buttonRow->addWidget(saveBtn);

    mainLayout->addLayout(buttonRow);

    m_descEdit->setFocus();
    qApp->installEventFilter(this); // a click outside the dialog closes it

    if (parent) {
        QWidget *win = parent->window();
        adjustSize();
        move(win->mapToGlobal(win->rect().center()) - rect().center());
    }
}

int BookmarkDialog::exec()
{
    // Stay non-modal so Wayland doesn't block clicks on MainWindow or close when switching apps;
    // qApp eventFilter still cancels on left-click outside this dialog inside sift.
    setWindowModality(Qt::NonModal);
    show();
    QEventLoop loop;
    connect(this, &QDialog::finished, &loop, &QEventLoop::quit);
    loop.exec();
    return result();
}

bool BookmarkDialog::eventFilter(QObject *watched, QEvent *event)
{
    // Clicking anywhere outside the dialog cancels it.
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

    // Highlight the whole field (not just the inner line edit) while it has the keyboard.
    if (watched == m_descEdit && (event->type() == QEvent::FocusIn || event->type() == QEvent::FocusOut)) {
        m_field->setProperty("focused", event->type() == QEvent::FocusIn);
        m_field->style()->unpolish(m_field);
        m_field->style()->polish(m_field);
    }
    return QDialog::eventFilter(watched, event);
}

void BookmarkDialog::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    const QRectF bounds = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
    painter.setBrush(palette().color(QPalette::Window));
    painter.setPen(QPen(palette().color(QPalette::Mid), 1));
    painter.drawRoundedRect(bounds, 14, 14);
}

void BookmarkDialog::showEvent(QShowEvent *event)
{
    // Blur the app behind the dialog (same effect as the theme picker and the Save dialog).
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

void BookmarkDialog::hideEvent(QHideEvent *event)
{
    if (m_blurTarget) {
        m_blurTarget->setGraphicsEffect(nullptr);
        m_blurTarget = nullptr;
    }
    QDialog::hideEvent(event);
}

QString BookmarkDialog::description() const
{
    return m_descEdit ? m_descEdit->text().trimmed() : QString();
}
