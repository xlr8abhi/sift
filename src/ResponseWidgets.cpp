#include "ResponseWidgets.h"

#include "AppFont.h"
#include "FoldingEdit.h"

#include <QAbstractScrollArea>
#include <QMouseEvent>
#include <QPlainTextEdit>
#include <QScrollBar>
#include <QWheelEvent>
#include <QtMath>
#include <QPainter>
#include <QPainterPath>
#include <QPointer>
#include <QSettings>
#include <QTimer>
#include <cmath>

IconButton::IconButton(Kind kind, QWidget *parent)
    : QAbstractButton(parent)
    , m_kind(kind)
{
    setFocusPolicy(Qt::NoFocus);
    setCursor(Qt::PointingHandCursor);
    setCheckable(kind == Kind::Wrap || kind == Kind::Zoom);
}

void IconButton::enterEvent(QEnterEvent *event)
{
    QAbstractButton::enterEvent(event);
    update();
}

void IconButton::leaveEvent(QEvent *event)
{
    QAbstractButton::leaveEvent(event);
    update();
}

void IconButton::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    const bool lit = isChecked() || underMouse();
    QColor ink = palette().color(lit ? QPalette::Text : QPalette::PlaceholderText);
    if (lit) {
        QColor wash = palette().color(QPalette::Text);
        wash.setAlpha(isDown() ? 44 : isChecked() ? 34 : 20);
        p.setPen(Qt::NoPen);
        p.setBrush(wash);
        p.drawRoundedRect(QRectF(rect()).adjusted(1, 1, -1, -1), 6, 6);
    }

    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(ink, 1.4, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    const qreal cx = width() / 2.0;
    const qreal cy = height() / 2.0;

    if (m_kind == Kind::Search) {
        p.drawEllipse(QPointF(cx - 1.5, cy - 1.5), 4.5, 4.5);
        p.drawLine(QPointF(cx + 1.8, cy + 1.8), QPointF(cx + 5.5, cy + 5.5));
    } else if (m_kind == Kind::Copy) {
        p.drawRoundedRect(QRectF(cx - 6, cy - 3, 8, 9.5), 1.6, 1.6);
        QPainterPath back;
        back.moveTo(cx - 3, cy - 3);
        back.lineTo(cx - 3, cy - 6);
        back.lineTo(cx + 5, cy - 6);
        back.lineTo(cx + 5, cy + 3);
        back.lineTo(cx + 2, cy + 3);
        p.drawPath(back);
    } else if (m_kind == Kind::Save) {
        QPainterPath disk;
        disk.moveTo(cx - 6, cy - 6);
        disk.lineTo(cx + 3.5, cy - 6);
        disk.lineTo(cx + 6, cy - 3.5);
        disk.lineTo(cx + 6, cy + 6);
        disk.lineTo(cx - 6, cy + 6);
        disk.closeSubpath();
        p.drawPath(disk);
        p.drawRect(QRectF(cx - 3.2, cy - 6, 5.2, 4));
        p.drawRect(QRectF(cx - 3.5, cy + 0.5, 7, 5.5));
    } else if (m_kind == Kind::Zoom) {
        // Two diagonal corner arrows pointing outward (top-right and bottom-left)
        p.drawLine(QPointF(cx + 1.5, cy - 1.5), QPointF(cx + 5.5, cy - 5.5));
        p.drawLine(QPointF(cx + 2.0, cy - 5.5), QPointF(cx + 5.5, cy - 5.5));
        p.drawLine(QPointF(cx + 5.5, cy - 5.5), QPointF(cx + 5.5, cy - 2.0));

        p.drawLine(QPointF(cx - 1.5, cy + 1.5), QPointF(cx - 5.5, cy + 5.5));
        p.drawLine(QPointF(cx - 2.0, cy + 5.5), QPointF(cx - 5.5, cy + 5.5));
        p.drawLine(QPointF(cx - 5.5, cy + 5.5), QPointF(cx - 5.5, cy + 2.0));
    } else {
        p.drawLine(QPointF(cx - 6, cy - 4.5), QPointF(cx + 6, cy - 4.5));
        QPainterPath path;
        path.moveTo(cx - 6, cy);
        path.lineTo(cx + 3, cy);
        path.arcTo(QRectF(cx + 1, cy, 4, 4), 90, -180);
        path.lineTo(cx - 2, cy + 4);
        p.drawPath(path);
        p.drawLine(QPointF(cx - 2, cy + 4), QPointF(cx, cy + 2));
        p.drawLine(QPointF(cx - 2, cy + 4), QPointF(cx, cy + 6));
        p.drawLine(QPointF(cx - 6, cy + 4), QPointF(cx - 4, cy + 4));
    }
}

PathBar::PathBar(QWidget *parent)
    : QWidget(parent)
{
    setFont(AppFont::mono());
}

QSize PathBar::sizeHint() const
{
    return QSize(100, QFontMetrics(font()).height() + 12);
}

void PathBar::setPath(const QString &path)
{
    if (path == m_path)
        return;
    m_path = path;
    m_copied = false;
    update();
}

void PathBar::setBusy(bool busy)
{
    if (busy == m_busy)
        return;
    m_busy = busy;
    update();
}

void PathBar::flashCopied()
{
    m_copied = true;
    update();
    QPointer<PathBar> self(this);
    QTimer::singleShot(1300, this, [self] {
        if (self) {
            self->m_copied = false;
            self->update();
        }
    });
}

void PathBar::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    const QColor text = palette().color(QPalette::Text);
    const QColor dim = palette().color(QPalette::PlaceholderText);

    QColor line = text;
    line.setAlpha(36);
    p.fillRect(0, 0, width(), 1, line);
    if (m_busy)
        return;

    const QFontMetrics fm(font());
    QFont small = font();
    small.setPointSizeF(qMax(7.0, font().pointSizeF() - 1.5));
    const QFontMetrics sfm(small);

    // Only the "Copied" confirmation uses the right-hand side; the rest of the strip is for the path
    const QString hint = m_copied ? tr("Copied") : QString();
    const int hintWidth = hint.isEmpty() ? 0 : sfm.horizontalAdvance(hint) + 12;

    const QRect area = rect().adjusted(12, 1, -12 - hintWidth, 0);
    if (m_path.isEmpty()) {
        p.setPen(dim);
        p.drawText(area, Qt::AlignVCenter | Qt::AlignLeft, fm.elidedText(tr("Hover a line to see its path"), Qt::ElideRight, area.width()));
        return;
    }
    p.setPen(text);
    p.drawText(area, Qt::AlignVCenter | Qt::AlignLeft, fm.elidedText(m_path, Qt::ElideMiddle, area.width()));

    p.setFont(small);
    p.setPen(m_copied ? palette().color(QPalette::Text) : dim);
    p.drawText(rect().adjusted(0, 1, -12, 0), Qt::AlignVCenter | Qt::AlignRight, hint);
}

namespace {

constexpr int kFrameMs = 16;
constexpr qreal kStartSpeed = 220; // px/s needed to glide at all
constexpr qreal kStopSpeed = 20;   // px/s at which the glide ends
constexpr qreal kMaxSpeed = 10000; // px/s
constexpr qreal kTau = 0.7;        // seconds for the speed to fall to 1/e

int g_scrollMultiplier = 0;

int effectiveMultiplier()
{
    if (g_scrollMultiplier <= 0) {
        QSettings settings(QSettings::IniFormat, QSettings::UserScope, "sift", "sift");
        g_scrollMultiplier = qBound(1, settings.value("slippery_scroll", 1).toInt(), 7);
    }
    return g_scrollMultiplier;
}

}

int KineticScroll::multiplier()
{
    return effectiveMultiplier();
}

void KineticScroll::setMultiplier(int factor)
{
    g_scrollMultiplier = qBound(1, factor, 7);
    QSettings settings(QSettings::IniFormat, QSettings::UserScope, "sift", "sift");
    settings.setValue("slippery_scroll", g_scrollMultiplier);
}

void KineticScroll::restoreSaved()
{
    QSettings settings(QSettings::IniFormat, QSettings::UserScope, "sift", "sift");
    g_scrollMultiplier = qBound(1, settings.value("slippery_scroll", 1).toInt(), 7);
}

void KineticScroll::stop()
{
    m_idle.stop();
    m_frame.stop();
    m_velocityX = 0;
    m_velocityY = 0;
}

bool KineticScroll::isScrolling() const
{
    return m_frame.isActive() || m_idle.isActive();
}

void KineticScroll::stopFor(QAbstractScrollArea *area)
{
    if (!area)
        return;
    const auto list = area->findChildren<KineticScroll *>();
    for (auto *scroll : list)
        scroll->stop();
}

bool KineticScroll::isScrolling(QAbstractScrollArea *area)
{
    if (!area)
        return false;
    const auto list = area->findChildren<KineticScroll *>();
    for (auto *scroll : list) {
        if (scroll->isScrolling())
            return true;
    }
    return false;
}

KineticScroll::KineticScroll(QAbstractScrollArea *area)
    : QObject(area)
    , m_area(area)
    , m_edit(qobject_cast<QPlainTextEdit *>(area) ? dynamic_cast<FoldingEdit *>(area) : nullptr)
{
    m_idle.setSingleShot(true);
    m_idle.setInterval(55);
    m_frame.setInterval(kFrameMs);
    connect(&m_idle, &QTimer::timeout, this, &KineticScroll::startGlide);
    connect(&m_frame, &QTimer::timeout, this, &KineticScroll::glide);
    area->viewport()->installEventFilter(this);
}

// QTextBrowser scrolls by pixel already; FoldingEdit has a pixel position of its own.
// Any other QPlainTextEdit would move a whole line per step (not used here).
qreal KineticScroll::unitPx() const
{
    return qobject_cast<QPlainTextEdit *>(m_area) && !m_edit ? qMax(1, m_area->fontMetrics().lineSpacing()) : 1;
}

qreal KineticScroll::positionX() const
{
    return m_area->horizontalScrollBar()->value();
}

qreal KineticScroll::positionY() const
{
    return m_edit ? m_edit->scrollPixels() : m_area->verticalScrollBar()->value() * unitPx();
}

qreal KineticScroll::limitX() const
{
    return m_area->horizontalScrollBar()->maximum();
}

qreal KineticScroll::limitY() const
{
    return m_edit ? m_edit->maxScrollPixels() : m_area->verticalScrollBar()->maximum() * unitPx();
}

void KineticScroll::moveTo(qreal pixelsX, qreal pixelsY)
{
    if (limitX() > 0) {
        pixelsX = qBound<qreal>(0, pixelsX, limitX());
        m_area->horizontalScrollBar()->setValue(qRound(pixelsX));
    }
    if (limitY() > 0 || m_edit) {
        pixelsY = qBound<qreal>(0, pixelsY, limitY());
        if (m_edit)
            m_edit->setScrollPixels(pixelsY);
        else
            m_area->verticalScrollBar()->setValue(qRound(pixelsY / unitPx()));
    }
}

bool KineticScroll::eventFilter(QObject *watched, QEvent *event)
{
    if (watched != m_area->viewport())
        return QObject::eventFilter(watched, event);
    if (event->type() == QEvent::Wheel)
        return wheel(static_cast<QWheelEvent *>(event));
    if (event->type() == QEvent::MouseButtonPress) {
        m_frame.stop();
        m_velocityX = 0;
        m_velocityY = 0;
    }
    return false;
}

bool KineticScroll::wheel(QWheelEvent *event)
{
    if (event->modifiers() & Qt::ControlModifier)
        return false; // zoom
    if (event->phase() == Qt::ScrollMomentum)
        return true; // the platform already glides (macOS); do not add ours on top

    const QPoint pixel = event->pixelDelta();
    const QPoint angle = event->angleDelta();

    const bool hasPixel = !pixel.isNull();
    const bool hasAngle = !angle.isNull();
    if (!hasPixel && !hasAngle)
        return false;

    qreal dx = 0;
    qreal dy = 0;
    if (hasPixel) {
        dx = pixel.x();
        dy = pixel.y();
    } else {
        dx = angle.x() / 120.0 * 45.0;
        dy = angle.y() / 120.0 * 45.0;
    }

    if (qFuzzyIsNull(dx) && qFuzzyIsNull(dy))
        return false;

    const bool canScrollX = limitX() > 0 && !qFuzzyIsNull(dx);
    const bool canScrollY = limitY() > 0 && !qFuzzyIsNull(dy);
    if (!canScrollX && !canScrollY)
        return false;

    m_frame.stop();

    const qreal moveX = -dx; // wheel right = content moves left = larger position
    const qreal moveY = -dy; // wheel down = content moves up = larger position
    const qreal dt = m_last.isValid() ? qMax<qreal>(4, m_last.nsecsElapsed() / 1e6) : 16;
    const bool fresh = !m_last.isValid() || m_last.elapsed() > 120;

    if (canScrollX) {
        const qreal instantX = moveX / dt * 1000.0;
        m_velocityX = fresh ? instantX * 0.4 : m_velocityX * 0.55 + instantX * 0.45;
    } else {
        m_velocityX = 0;
    }

    if (canScrollY) {
        const qreal instantY = moveY / dt * 1000.0;
        m_velocityY = fresh ? instantY * 0.4 : m_velocityY * 0.55 + instantY * 0.45;
    } else {
        m_velocityY = 0;
    }

    m_last.restart();

    moveTo(positionX() + (canScrollX ? moveX : 0), positionY() + (canScrollY ? moveY : 0));
    m_idle.start();
    event->accept();
    return true;
}

void KineticScroll::startGlide()
{
    const int mult = effectiveMultiplier();
    const qreal maxSpeed = kMaxSpeed + (mult - 1) * 2000.0;
    m_velocityX = qBound(-maxSpeed, m_velocityX, maxSpeed);
    m_velocityY = qBound(-maxSpeed, m_velocityY, maxSpeed);

    const qreal startSpeed = qMax(40.0, kStartSpeed / std::sqrt(static_cast<qreal>(mult)));
    if (qAbs(m_velocityX) < startSpeed)
        m_velocityX = 0;
    if (qAbs(m_velocityY) < startSpeed)
        m_velocityY = 0;

    if (m_velocityX == 0 && m_velocityY == 0)
        return; // slow stop: it stays exactly where it is

    m_clock.start();
    m_frame.start();
}

void KineticScroll::glide()
{
    const qreal dt = qMin<qreal>(0.05, m_clock.restart() / 1000.0);
    const qreal beforeX = positionX();
    const qreal beforeY = positionY();

    const qreal nextX = beforeX + m_velocityX * dt;
    const qreal nextY = beforeY + m_velocityY * dt;

    moveTo(nextX, nextY);

    const int mult = effectiveMultiplier();
    const qreal tau = kTau * mult;
    m_velocityX *= qExp(-dt / tau);
    m_velocityY *= qExp(-dt / tau);

    const bool wallX = (m_velocityX == 0) || qFuzzyCompare(beforeX + 1, positionX() + 1);
    const bool wallY = (m_velocityY == 0) || qFuzzyCompare(beforeY + 1, positionY() + 1);

    const qreal stopSpeed = qMax(5.0, kStopSpeed / mult);
    if (qAbs(m_velocityX) < stopSpeed || wallX)
        m_velocityX = 0;
    if (qAbs(m_velocityY) < stopSpeed || wallY)
        m_velocityY = 0;

    if (m_velocityX == 0 && m_velocityY == 0) {
        m_frame.stop();
    }
}
