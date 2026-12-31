#include "MultipartTable.h"
#include "AppFont.h"

#include <QAbstractButton>
#include <QCheckBox>
#include <QDir>
#include <QEvent>
#include <QFileDialog>
#include <QFileInfo>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QImageReader>
#include <QLabel>
#include <QLineEdit>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QScreen>
#include <QScrollArea>
#include <QTableWidget>
#include <QTimer>
#include <QToolButton>
#include <QVBoxLayout>

namespace {

QString formatBytes(qint64 bytes)
{
    if (bytes < 1024)
        return QStringLiteral("%1 B").arg(bytes);
    if (bytes < 1024 * 1024)
        return QStringLiteral("%1 KB").arg(bytes / 1024.0, 0, 'f', 1);
    return QStringLiteral("%1 MB").arg(bytes / (1024.0 * 1024.0), 0, 'f', 2);
}

QString expandPath(QString path)
{
    path = path.trimmed();
    if (path.startsWith(QStringLiteral("~/")))
        path = QDir::homePath() + path.mid(1);
    return path;
}

// Lightweight auto-closing image preview popup shown on hover over a File field.
// Uses QImageReader::setScaledSize so large images never stall the UI.
class ImagePreviewPopup : public QWidget
{
public:
    explicit ImagePreviewPopup(QWidget *parent = nullptr)
        : QWidget(parent, Qt::ToolTip | Qt::FramelessWindowHint)
    {
        setAttribute(Qt::WA_TranslucentBackground);
        setAttribute(Qt::WA_ShowWithoutActivating);
        setAttribute(Qt::WA_TransparentForMouseEvents);

        auto *layout = new QVBoxLayout(this);
        layout->setContentsMargins(10, 10, 10, 10);
        layout->setSpacing(6);

        m_imageLabel = new QLabel(this);
        m_imageLabel->setAlignment(Qt::AlignCenter);
        layout->addWidget(m_imageLabel);

        m_metaLabel = new QLabel(this);
        QFont mf = AppFont::mono();
        if (mf.pointSizeF() > 0)
            mf.setPointSizeF(qMax(8.0, mf.pointSizeF() * 0.88));
        m_metaLabel->setFont(mf);
        m_metaLabel->setAlignment(Qt::AlignCenter);
        m_metaLabel->setObjectName("meta");
        layout->addWidget(m_metaLabel);
    }

    bool showForFile(const QString &rawPath, QWidget *anchor)
    {
        const QString path = expandPath(rawPath);
        const QFileInfo fi(path);
        if (!fi.exists() || !fi.isFile())
            return false;

        QImageReader reader(path);
        reader.setAutoTransform(true);
        if (!reader.canRead())
            return false;

        const QSize origSize = reader.size();
        const QSize maxThumb(260, 180);
        if (origSize.isValid() && (origSize.width() > maxThumb.width() || origSize.height() > maxThumb.height()))
            reader.setScaledSize(origSize.scaled(maxThumb, Qt::KeepAspectRatio));

        const QImage img = reader.read();
        if (img.isNull())
            return false;

        const QPixmap pm = QPixmap::fromImage(
            (img.width() > maxThumb.width() || img.height() > maxThumb.height())
                ? img.scaled(maxThumb, Qt::KeepAspectRatio, Qt::SmoothTransformation)
                : img);

        m_imageLabel->setPixmap(pm);
        m_imageLabel->setFixedSize(pm.size());

        const QSize displayRes = origSize.isValid() ? origSize : img.size();
        const QString metaLine = QStringLiteral("%1 \u00d7 %2 \u00b7 %3")
                                     .arg(displayRes.width())
                                     .arg(displayRes.height())
                                     .arg(formatBytes(fi.size()));
        const QFontMetrics fm = m_metaLabel->fontMetrics();
        const int metaW = fm.horizontalAdvance(metaLine) + 4;
        const int contentW = qMax(pm.width(), metaW);
        const QString name = fm.elidedText(fi.fileName(), Qt::ElideMiddle, contentW - 2);
        m_metaLabel->setFixedWidth(contentW);
        m_metaLabel->setText(name + QLatin1Char('\n') + metaLine);

        if (auto *vlay = qobject_cast<QVBoxLayout *>(layout()))
            vlay->setAlignment(m_imageLabel, Qt::AlignHCenter);
        setFixedWidth(contentW + 20); // 10px left + 10px right padding
        adjustSize();

        // Position directly below (or above if near the bottom edge) the anchor widget.
        const QRect anchorGlobal(anchor->mapToGlobal(QPoint(0, 0)), anchor->size());
        QPoint pos(anchorGlobal.left(), anchorGlobal.bottom() + 6);
        if (const QScreen *screen = anchor->screen() ? anchor->screen() : QGuiApplication::primaryScreen()) {
            const QRect avail = screen->availableGeometry();
            if (pos.y() + height() > avail.bottom() && anchorGlobal.top() - height() - 6 >= avail.top())
                pos.setY(anchorGlobal.top() - height() - 6);
            if (pos.x() + width() > avail.right())
                pos.setX(avail.right() - width() - 4);
            if (pos.x() < avail.left())
                pos.setX(avail.left() + 4);
        }
        move(pos);
        show();
        return true;
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);
        const QRectF r = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
        p.setBrush(palette().color(QPalette::Window));
        p.setPen(QPen(palette().color(QPalette::Mid), 1));
        p.drawRoundedRect(r, 10, 10);
    }

private:
    QLabel *m_imageLabel = nullptr;
    QLabel *m_metaLabel = nullptr;
};

QIcon textFieldIcon(const QColor &color)
{
    QPixmap pm(32, 32);
    pm.fill(Qt::transparent);
    pm.setDevicePixelRatio(2.0);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setPen(QPen(color, 1.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.drawLine(QPointF(2.5, 4.5), QPointF(13.5, 4.5));
    p.drawLine(QPointF(2.5, 8.0), QPointF(13.5, 8.0));
    p.drawLine(QPointF(2.5, 11.5), QPointF(9.5, 11.5));
    return QIcon(pm);
}

QIcon fileFieldIcon(const QColor &color)
{
    QPixmap pm(32, 32);
    pm.fill(Qt::transparent);
    pm.setDevicePixelRatio(2.0);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setPen(QPen(color, 1.4, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    QPainterPath doc;
    doc.moveTo(4.0, 2.5);
    doc.lineTo(9.5, 2.5);
    doc.lineTo(12.5, 5.5);
    doc.lineTo(12.5, 13.5);
    doc.lineTo(4.0, 13.5);
    doc.closeSubpath();
    p.drawPath(doc);
    p.drawLine(QPointF(9.5, 2.5), QPointF(9.5, 5.5));
    p.drawLine(QPointF(9.5, 5.5), QPointF(12.5, 5.5));
    return QIcon(pm);
}

class TrashButton : public QToolButton
{
public:
    explicit TrashButton(QWidget *parent = nullptr)
        : QToolButton(parent)
    {
        setCursor(Qt::PointingHandCursor);
        setFocusPolicy(Qt::NoFocus);
        setToolTip(tr("Remove field"));
        setFixedSize(24, 22);
        setAttribute(Qt::WA_Hover, true);
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);
        const bool lit = underMouse();
        const QPalette &pal = palette();
        if (lit) {
            QColor wash = pal.color(QPalette::Text);
            wash.setAlpha(34);
            p.setPen(Qt::NoPen);
            p.setBrush(wash);
            p.drawRoundedRect(QRectF(rect()).adjusted(1, 1, -1, -1), 6, 6);
        }
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(pal.color(lit ? QPalette::Text : QPalette::PlaceholderText),
                      1.4, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        const qreal cx = rect().center().x() + 0.5;
        const qreal cy = rect().center().y() + 0.5;
        p.drawLine(QPointF(cx - 5.5, cy - 4), QPointF(cx + 5.5, cy - 4));
        p.drawLine(QPointF(cx - 2, cy - 4), QPointF(cx - 2, cy - 6));
        p.drawLine(QPointF(cx - 2, cy - 6), QPointF(cx + 2, cy - 6));
        p.drawLine(QPointF(cx + 2, cy - 6), QPointF(cx + 2, cy - 4));
        QPainterPath body;
        body.moveTo(cx - 4.5, cy - 2);
        body.lineTo(cx - 3.8, cy + 5.5);
        body.lineTo(cx + 3.8, cy + 5.5);
        body.lineTo(cx + 4.5, cy - 2);
        p.drawPath(body);
        p.drawLine(QPointF(cx - 1.5, cy), QPointF(cx - 1.5, cy + 3.5));
        p.drawLine(QPointF(cx + 1.5, cy), QPointF(cx + 1.5, cy + 3.5));
    }

    void enterEvent(QEnterEvent *event) override
    {
        QToolButton::enterEvent(event);
        update();
    }

    void leaveEvent(QEvent *event) override
    {
        QToolButton::leaveEvent(event);
        update();
    }
};

static QColor mixColor(const QColor &a, const QColor &b, qreal t)
{
    return QColor::fromRgbF(a.redF() * (1 - t) + b.redF() * t,
                            a.greenF() * (1 - t) + b.greenF() * t,
                            a.blueF() * (1 - t) + b.blueF() * t);
}

class ModeSelector : public QWidget
{
    Q_OBJECT

public:
    explicit ModeSelector(QWidget *parent)
        : QWidget(parent)
    {
        setFixedWidth(53);
        setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
        setMouseTracking(true);
        setCursor(Qt::PointingHandCursor);
        setToolTip(tr("Choose Text or File for the new row"));
    }

    bool isFile() const { return m_isFile; }
    void setFile(bool isFile)
    {
        if (m_isFile == isFile)
            return;
        m_isFile = isFile;
        update();
        emit modeChanged(m_isFile);
    }

signals:
    void modeChanged(bool isFile);

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);
        const QColor text = palette().color(QPalette::Text);
        const QColor base = palette().color(QPalette::Base);
        const QColor accent = palette().color(QPalette::Highlight);
        const QColor muted = palette().color(QPalette::PlaceholderText);

        // Embedded inside the trailing Key dashed box: subtle left separator, no duplicate border.
        const QRectF bounds = QRectF(rect());
        p.setPen(QPen(mixColor(base, text, 0.16), 1));
        p.drawLine(QPointF(0.5, bounds.top() + 3), QPointF(0.5, bounds.bottom() - 3));

        const QRectF leftHalf(4.0, bounds.top() + 1.0, 24.0, bounds.height() - 2.0);
        const QRectF rightHalf(28.0, bounds.top() + 1.0, 24.0, bounds.height() - 2.0);

        QColor wash = accent;
        wash.setAlpha(42);
        p.setPen(Qt::NoPen);
        p.setBrush(wash);
        p.drawRoundedRect(m_isFile ? rightHalf : leftHalf, 4, 4);

        const QIcon tIcon = textFieldIcon(m_isFile ? muted : accent);
        const QIcon fIcon = fileFieldIcon(m_isFile ? accent : muted);
        const QRect tRect(QPoint(qRound(leftHalf.center().x()) - 6, qRound(leftHalf.center().y()) - 6), QSize(13, 13));
        const QRect fRect(QPoint(qRound(rightHalf.center().x()) - 6, qRound(rightHalf.center().y()) - 6), QSize(13, 13));
        tIcon.paint(&p, tRect, Qt::AlignCenter);
        fIcon.paint(&p, fRect, Qt::AlignCenter);
    }

    void mousePressEvent(QMouseEvent *event) override
    {
        if (event->button() != Qt::LeftButton)
            return;
        const bool pickFile = event->position().x() >= 28.0;
        if (pickFile != m_isFile) {
            m_isFile = pickFile;
            update();
            emit modeChanged(m_isFile);
        }
    }

private:
    bool m_isFile = false;
};

// Single editable multipart row laid out on the exact same 3-column grid as KeyValueTable
// (checkbox | 50% key | 50% value) with synced row height, divider color, dashed box geometry,
// and text padding. Type toggle / ModeSelector live inside the right end of the Key cell so
// Key and Value widths and x-offsets always match Form exactly.
class MultipartRowWidget : public QWidget
{
    Q_OBJECT

public:
    explicit MultipartRowWidget(const MultipartTable::Row &row, bool trailing, int rowHeight, int checkWidth,
                                QWidget *parent = nullptr)
        : QWidget(parent)
        , m_trailing(trailing)
        , m_rowHeight(rowHeight)
        , m_checkWidth(checkWidth)
    {
        setFixedHeight(m_rowHeight);
        setAttribute(Qt::WA_Hover, true);
        setMouseTracking(true);

        auto *layout = new QHBoxLayout(this);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->setSpacing(0);

        auto retain = [](QWidget *w) {
            QSizePolicy sp = w->sizePolicy();
            sp.setRetainSizeWhenHidden(true);
            w->setSizePolicy(sp);
        };

        auto makeBareEdit = [](const QString &text, QWidget *parent) {
            auto *edit = new QLineEdit(parent);
            edit->setFont(AppFont::mono());
            edit->setFrame(false);
            edit->setTextMargins(0, 0, 0, 0);
            edit->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
            edit->setStyleSheet(QStringLiteral(
                "QLineEdit, QLineEdit:focus { border: none; background: transparent; padding: 0; margin: 0; }"));
            edit->setText(text);
            edit->setCursorPosition(0);
            return edit;
        };

        // Checkbox column: matches KeyValueTable column 0 width.
        m_checkCell = new QWidget(this);
        m_checkCell->setFixedWidth(m_checkWidth);
        auto *checkLayout = new QHBoxLayout(m_checkCell);
        checkLayout->setContentsMargins(0, 0, 0, 0);
        checkLayout->setAlignment(Qt::AlignCenter);
        m_enabled = new QCheckBox(m_checkCell);
        m_enabled->setChecked(row.enabled);
        m_enabled->setToolTip(tr("Include this field"));
        retain(m_enabled);
        checkLayout->addWidget(m_enabled);
        layout->addWidget(m_checkCell);

        // Key column (stretch 1): exact 1:1 split with Value column.
        m_keyCell = new QWidget(this);
        m_keyCellLayout = new QHBoxLayout(m_keyCell);
        m_keyCellLayout->setSpacing(0);

        m_keyBox = new QWidget(m_keyCell);
        m_keyBoxLayout = new QHBoxLayout(m_keyBox);
        m_keyBoxLayout->setAlignment(Qt::AlignVCenter);

        m_key = makeBareEdit(row.key, m_keyBox);
        m_key->installEventFilter(this);
        m_keyBoxLayout->addWidget(m_key, 1);

        m_kind = new QToolButton(m_keyBox);
        m_kind->setObjectName("chip");
        m_kind->setCheckable(true);
        m_kind->setChecked(row.isFile);
        m_kind->setFocusPolicy(Qt::NoFocus);
        m_kind->setCursor(Qt::PointingHandCursor);
        m_kind->setIconSize(QSize(14, 14));
        m_kind->setFixedSize(24, 24);
        m_kind->setStyleSheet(
            "QToolButton#chip { background: transparent; border: 1px solid transparent; padding: 0; border-radius: 5px; }"
            "QToolButton#chip:hover { border-color: palette(mid); background: rgba(128,128,128,0.12); }"
            "QToolButton#chip:checked { border-color: transparent; background: rgba(128,128,128,0.12); }");
        m_keyBoxLayout->addWidget(m_kind);

        m_modeSelector = new ModeSelector(m_keyBox);
        m_modeSelector->setFile(row.isFile);
        m_keyBoxLayout->addWidget(m_modeSelector);

        m_keyCellLayout->addWidget(m_keyBox);
        layout->addWidget(m_keyCell, 1);

        // Value column (stretch 1): exact 1:1 split with Key column.
        m_valueCell = new QWidget(this);
        m_valueCellLayout = new QHBoxLayout(m_valueCell);
        m_valueCellLayout->setSpacing(0);

        m_valueBox = new QWidget(m_valueCell);
        m_valueBoxLayout = new QHBoxLayout(m_valueBox);
        m_valueBoxLayout->setAlignment(Qt::AlignVCenter);

        m_value = makeBareEdit(row.value, m_valueBox);
        m_value->installEventFilter(this);
        m_valueBoxLayout->addWidget(m_value, 1);

        m_browse = new QPushButton(tr("Browse…"), m_valueBox);
        m_browse->setCursor(Qt::PointingHandCursor);
        m_browse->setStyleSheet(
            "QPushButton { padding: 0 9px; border: 1px solid palette(mid); border-radius: 5px; "
            "background: transparent; color: palette(placeholder-text); }"
            "QPushButton:hover { border-color: palette(highlight); color: palette(text); }");
        m_valueBoxLayout->addWidget(m_browse);

        m_remove = new TrashButton(m_valueBox);
        m_remove->hide();
        m_valueBoxLayout->addWidget(m_remove);

        m_valueCellLayout->addWidget(m_valueBox);
        layout->addWidget(m_valueCell, 1);

        m_hoverTimer = new QTimer(this);
        m_hoverTimer->setSingleShot(true);
        m_hoverTimer->setInterval(180);
        connect(m_hoverTimer, &QTimer::timeout, this, [this] {
            if (!m_kind->isChecked() || !m_value->underMouse())
                return;
            if (!m_preview)
                m_preview = new ImagePreviewPopup(this);
            if (!m_preview->showForFile(m_value->text(), m_value))
                m_preview->hide();
        });

        updateKindUi();

        connect(m_enabled, &QCheckBox::toggled, this, &MultipartRowWidget::changed);
        connect(m_key, &QLineEdit::textChanged, this, &MultipartRowWidget::changed);
        connect(m_value, &QLineEdit::textChanged, this, [this] {
            hidePreview();
            emit changed();
        });
        connect(m_kind, &QToolButton::toggled, this, [this](bool on) {
            hidePreview();
            m_modeSelector->setFile(on);
            updateKindUi();
            emit changed();
        });
        connect(m_modeSelector, &ModeSelector::modeChanged, this, [this](bool isFile) {
            m_kind->setChecked(isFile);
        });
        connect(m_browse, &QPushButton::clicked, this, [this] {
            hidePreview();
            const QString file = QFileDialog::getOpenFileName(this, tr("Choose file"));
            if (!file.isEmpty())
                m_value->setText(file);
        });
        connect(m_remove, &QToolButton::clicked, this, [this] {
            hidePreview();
            emit removeRequested();
        });
    }

    ~MultipartRowWidget() override { hidePreview(); }

    void setMetrics(int rowHeight, int checkWidth)
    {
        if (m_rowHeight == rowHeight && m_checkWidth == checkWidth)
            return;
        m_rowHeight = rowHeight;
        m_checkWidth = checkWidth;
        setFixedHeight(m_rowHeight);
        m_checkCell->setFixedWidth(m_checkWidth);
        updateKindUi();
        update();
    }

    MultipartTable::Row row() const
    {
        return {m_key->text().trimmed(), m_value->text().trimmed(), m_kind->isChecked(), m_enabled->isChecked()};
    }

    bool hasText() const
    {
        return !m_key->text().isEmpty() || !m_value->text().isEmpty();
    }

    bool isTrailing() const { return m_trailing; }
    void setTrailing(bool trailing)
    {
        if (m_trailing == trailing)
            return;
        m_trailing = trailing;
        updateKindUi();
    }

    void focusKey() { m_key->setFocus(); }
    void focusValue() { m_value->setFocus(); }

signals:
    void changed();
    void removeRequested();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override
    {
        if ((watched == m_key || watched == m_value)
            && (event->type() == QEvent::FocusIn || event->type() == QEvent::FocusOut)) {
            update();
        }
        if (watched == m_value) {
            switch (event->type()) {
            case QEvent::Enter:
                if (m_kind->isChecked() && !m_value->text().trimmed().isEmpty())
                    m_hoverTimer->start();
                break;
            case QEvent::Leave:
            case QEvent::MouseButtonPress:
            case QEvent::KeyPress:
            case QEvent::FocusOut:
            case QEvent::Hide:
                hidePreview();
                break;
            default:
                break;
            }
        }
        return QWidget::eventFilter(watched, event);
    }

    void hideEvent(QHideEvent *event) override
    {
        hidePreview();
        QWidget::hideEvent(event);
    }

    void changeEvent(QEvent *event) override
    {
        QWidget::changeEvent(event);
        if ((event->type() == QEvent::PaletteChange || event->type() == QEvent::StyleChange) && m_kind)
            updateKindUi();
    }

    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        const QColor text = palette().color(QPalette::Text);
        const QColor base = palette().color(QPalette::Base);
        const QColor divider = mixColor(base, text, 0.16); // matches %LN% in Style.cpp
        if (!m_trailing && m_rowHovered) {
            QColor wash = text;
            wash.setAlpha(14);
            p.fillRect(rect(), wash);
        }
        if (m_trailing) {
            p.setRenderHint(QPainter::Antialiasing, true);
            const QPair<QWidget *, QLineEdit *> boxes[] = {
                {m_keyBox, m_key},
                {m_valueBox, m_value},
            };
            for (const auto &entry : boxes) {
                const QRectF r = QRectF(QRect(entry.first->mapTo(this, QPoint(0, 0)), entry.first->size()))
                                     .adjusted(0.5, 0.5, -0.5, -0.5);
                if (entry.second->hasFocus()) {
                    p.setPen(QPen(palette().color(QPalette::Highlight), 1, Qt::SolidLine));
                    p.setBrush(base);
                } else {
                    p.setPen(QPen(mixColor(base, text, 0.22), 1, Qt::DashLine));
                    p.setBrush(mixColor(base, text, 0.04));
                }
                p.drawRoundedRect(r, 5, 5);
            }
            p.setRenderHint(QPainter::Antialiasing, false);
            p.setPen(divider);
            p.drawLine(0, height() - 1, m_checkWidth - 1, height() - 1);
        } else {
            p.setPen(divider);
            p.drawLine(0, height() - 1, width(), height() - 1);

            p.setRenderHint(QPainter::Antialiasing, true);
            const QPair<QWidget *, QLineEdit *> cells[] = {
                {m_keyCell, m_key},
                {m_valueCell, m_value},
            };
            for (const auto &entry : cells) {
                if (!entry.second->hasFocus())
                    continue;
                const QRect cellRect(entry.first->mapTo(this, QPoint(0, 0)), entry.first->size());
                const QRectF r = QRectF(cellRect.adjusted(1, 1, -1, -1)).adjusted(0.5, 0.5, -0.5, -0.5);
                p.setPen(QPen(palette().color(QPalette::Highlight), 1, Qt::SolidLine));
                p.setBrush(base);
                p.drawRoundedRect(r, 5, 5);
            }
        }
    }

    void enterEvent(QEnterEvent *event) override
    {
        QWidget::enterEvent(event);
        if (!m_trailing) {
            m_rowHovered = true;
            m_remove->setVisible(true);
            update();
        }
    }

    void leaveEvent(QEvent *event) override
    {
        QWidget::leaveEvent(event);
        if (!m_trailing) {
            m_rowHovered = false;
            m_remove->setVisible(false);
            update();
        }
    }

private:
    void hidePreview()
    {
        if (m_hoverTimer)
            m_hoverTimer->stop();
        if (m_preview)
            m_preview->hide();
    }

    void updateKindUi()
    {
        const bool isFile = m_kind->isChecked();
        const QColor ink = palette().color(isFile ? QPalette::Highlight : QPalette::PlaceholderText);
        m_kind->setIcon(isFile ? fileFieldIcon(ink) : textFieldIcon(ink));
        m_kind->setToolTip(isFile ? tr("File upload — click to switch to Text")
                                  : tr("Text field — click to switch to File"));

        m_enabled->setVisible(!m_trailing);
        m_remove->setVisible(!m_trailing && m_rowHovered);
        m_kind->setVisible(!m_trailing);
        m_modeSelector->setVisible(m_trailing);
        m_browse->setVisible(!m_trailing && isFile);

        m_browse->setFixedHeight(qBound(22, m_rowHeight - 12, 28));
        m_modeSelector->setFixedHeight(qMax(18, m_rowHeight - 14));

        if (m_trailing) {
            // Exact same outer box insets as KeyValueTable::RowDelegate::paint:
            // Key: adjusted(6, 4, -2, -4), Value: adjusted(2, 4, -6, -4).
            // Inner left margin 8 + QLineEdit's 2px internal margin = 10px (matches Form).
            m_keyCellLayout->setContentsMargins(6, 4, 2, 4);
            m_keyBoxLayout->setContentsMargins(8, 0, 3, 0);
            m_keyBoxLayout->setSpacing(4);
            m_valueCellLayout->setContentsMargins(2, 4, 6, 4);
            m_valueBoxLayout->setContentsMargins(8, 0, 6, 0);
            m_valueBoxLayout->setSpacing(0);
            m_key->setPlaceholderText(tr("Add key"));
            m_value->setPlaceholderText(isFile ? tr("Add file path") : tr("Add value"));
        } else {
            // Filled rows leave 1px bottom room for the hairline divider.
            // Inner left margin 8 + QLineEdit's 2px internal margin = 10px (matches Form).
            m_keyCellLayout->setContentsMargins(0, 0, 0, 1);
            m_keyBoxLayout->setContentsMargins(8, 0, 4, 0);
            m_keyBoxLayout->setSpacing(4);
            m_valueCellLayout->setContentsMargins(0, 0, 0, 1);
            m_valueBoxLayout->setContentsMargins(8, 0, 4, 0);
            m_valueBoxLayout->setSpacing(6);
            m_key->setPlaceholderText(QString());
            m_value->setPlaceholderText(QString());
        }
        update();
    }

    bool m_trailing = false;
    bool m_rowHovered = false;
    int m_rowHeight = 34;
    int m_checkWidth = 32;
    QWidget *m_checkCell = nullptr;
    QWidget *m_keyCell = nullptr;
    QHBoxLayout *m_keyCellLayout = nullptr;
    QWidget *m_keyBox = nullptr;
    QHBoxLayout *m_keyBoxLayout = nullptr;
    QWidget *m_valueCell = nullptr;
    QHBoxLayout *m_valueCellLayout = nullptr;
    QWidget *m_valueBox = nullptr;
    QHBoxLayout *m_valueBoxLayout = nullptr;
    QCheckBox *m_enabled = nullptr;
    QLineEdit *m_key = nullptr;
    QToolButton *m_kind = nullptr;
    ModeSelector *m_modeSelector = nullptr;
    QLineEdit *m_value = nullptr;
    QPushButton *m_browse = nullptr;
    TrashButton *m_remove = nullptr;
    QTimer *m_hoverTimer = nullptr;
    ImagePreviewPopup *m_preview = nullptr;
};

} // namespace

MultipartTable::MultipartTable(QWidget *parent)
    : QWidget(parent)
{
    setObjectName("multipartTable");
    setAttribute(Qt::WA_StyledBackground, true);

    auto *outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);
    outer->setSpacing(0);

    m_scroll = new QScrollArea(this);
    m_scroll->setObjectName("multipartScroll");
    m_scroll->setWidgetResizable(true);
    m_scroll->setFrameShape(QFrame::NoFrame);
    m_scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    m_rowsContainer = new QWidget(m_scroll);
    m_rowsContainer->setObjectName("multipartBody");
    m_rowsLayout = new QVBoxLayout(m_rowsContainer);
    m_rowsLayout->setContentsMargins(0, 0, 0, 0);
    m_rowsLayout->setSpacing(0);
    m_rowsLayout->addStretch(1);
    m_scroll->setWidget(m_rowsContainer);

    outer->addWidget(m_scroll, 1);

    normalize();
}

void MultipartTable::matchTable(QTableWidget *table)
{
    m_refTable = table;
    syncMetrics();
}

void MultipartTable::syncMetrics()
{
    if (!m_refTable)
        return;
    m_refTable->ensurePolished();
    if (!m_refTable->isVisible())
        m_refTable->resizeRowsToContents();
    int rh = 0;
    for (int r = 0; r < m_refTable->rowCount(); ++r) {
        const int h = m_refTable->rowHeight(r);
        if (h > 0 && (rh == 0 || h < rh))
            rh = h;
    }
    const int cw = m_refTable->columnWidth(0);
    setMetrics(rh > 0 ? rh : 34, cw > 0 ? cw : 32);
}

void MultipartTable::setMetrics(int rowHeight, int checkWidth)
{
    const int rh = qMax(24, rowHeight);
    const int cw = qMax(24, checkWidth);
    if (m_rowHeight == rh && m_checkWidth == cw)
        return;
    m_rowHeight = rh;
    m_checkWidth = cw;
    for (QWidget *w : m_rowWidgets) {
        if (auto *rw = qobject_cast<MultipartRowWidget *>(w))
            rw->setMetrics(m_rowHeight, m_checkWidth);
    }
}

void MultipartTable::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    syncMetrics();
}

void MultipartTable::addRowWidget(const Row &row, bool trailing)
{
    auto *rw = new MultipartRowWidget(row, trailing, m_rowHeight, m_checkWidth, m_rowsContainer);
    const int insertPos = qMax(0, m_rowsLayout->count() - 1);
    m_rowsLayout->insertWidget(insertPos, rw);
    m_rowWidgets.append(rw);

    connect(rw, &MultipartRowWidget::changed, this, [this] {
        if (m_busy)
            return;
        normalize();
        emit changed();
    });
    connect(rw, &MultipartRowWidget::removeRequested, this, [this, rw] {
        m_rowWidgets.removeOne(rw);
        m_rowsLayout->removeWidget(rw);
        rw->deleteLater();
        normalize();
        if (!m_busy)
            emit changed();
    });
}

void MultipartTable::normalize()
{
    if (m_busy)
        return;
    m_busy = true;

    // Ensure there is always an empty trailing "type here" row at the bottom.
    if (m_rowWidgets.isEmpty()) {
        addRowWidget({QString(), QString(), false, true}, true);
    } else {
        // Promote every non-last row to normal; if the last row has text, promote it and append a fresh trailing row.
        for (int i = 0; i < m_rowWidgets.size() - 1; ++i) {
            if (auto *rw = qobject_cast<MultipartRowWidget *>(m_rowWidgets.at(i)))
                rw->setTrailing(false);
        }
        auto *last = qobject_cast<MultipartRowWidget *>(m_rowWidgets.last());
        if (last && last->hasText()) {
            last->setTrailing(false);
            addRowWidget({QString(), QString(), false, true}, true);
        } else if (last) {
            last->setTrailing(true);
        }
    }

    m_busy = false;
}

void MultipartTable::clearRows()
{
    for (QWidget *w : m_rowWidgets) {
        m_rowsLayout->removeWidget(w);
        delete w;
    }
    m_rowWidgets.clear();
}

QList<MultipartPart> MultipartTable::parts(bool enabledOnly) const
{
    QList<MultipartPart> out;
    for (QWidget *w : m_rowWidgets) {
        auto *rw = qobject_cast<MultipartRowWidget *>(w);
        if (!rw || rw->isTrailing())
            continue;
        const Row r = rw->row();
        if (r.key.isEmpty())
            continue;
        if (enabledOnly && !r.enabled)
            continue;
        out.append({r.key, r.value, r.isFile});
    }
    return out;
}

QList<MultipartTable::Row> MultipartTable::rows() const
{
    QList<Row> out;
    for (QWidget *w : m_rowWidgets) {
        auto *rw = qobject_cast<MultipartRowWidget *>(w);
        if (!rw || rw->isTrailing())
            continue;
        const Row r = rw->row();
        if (r.key.isEmpty() && r.value.isEmpty())
            continue;
        out.append(r);
    }
    return out;
}

void MultipartTable::setRows(const QList<Row> &rows)
{
    m_busy = true;
    clearRows();
    for (const Row &r : rows)
        addRowWidget(r, false);
    m_busy = false;
    normalize();
}

int MultipartTable::activeCount() const
{
    return parts(true).size();
}

bool MultipartTable::isEmpty() const
{
    return rows().isEmpty();
}

#include "MultipartTable.moc"
