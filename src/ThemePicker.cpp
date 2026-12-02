#include "AppFont.h"
#include "ResponseWidgets.h"
#include "ThemePicker.h"
#include <QTimer>

#include <QApplication>
#include <QButtonGroup>
#include <QFontDatabase>
#include <QFrame>
#include <QGraphicsBlurEffect>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMainWindow>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QStyledItemDelegate>
#include <QStyleOptionToolButton>
#include <QToolButton>
#include <QVBoxLayout>
#include <QWindow>
#include <algorithm>
#include <cmath>

namespace {

enum class Glyph { None, Moon, Sun };

// The picker ignores the app-wide font size and weight (Settings): everything in it is 11 pt, normal weight.
constexpr qreal kPickerPt = 11.0;

QFont pickerMono()
{
    QFont f = QFontDatabase::systemFont(QFontDatabase::FixedFont);
    f.setPointSizeF(kPickerPt);
    f.setWeight(QFont::Normal);
    return f;
}

QColor mixColors(const QColor &a, const QColor &b, qreal t)
{
    return QColor::fromRgbF(a.redF() * (1 - t) + b.redF() * t,
                            a.greenF() * (1 - t) + b.greenF() * t,
                            a.blueF() * (1 - t) + b.blueF() * t);
}

// Foreground of a theme. The "System" theme has no "white" entry, so pick a readable ink for its base.
QColor themeFg(const Theme &theme)
{
    const QColor bg = theme.color("black", QColor("#202020"));
    return theme.color("white", bg.lightness() < 128 ? QColor("#e6e6e6") : QColor("#1a1a1a"));
}

const QStringList &accentKeys()
{
    static const QStringList keys = {"red", "orange", "yellow", "green", "blue", "purple"};
    return keys;
}

// Draws a ~10px moon or sun centred on (cx, cy). The caller sets the pen and clears the brush.
void drawGlyph(QPainter &p, Glyph glyph, qreal cx, qreal cy)
{
    if (glyph == Glyph::Moon) {
        QPainterPath moon;
        moon.moveTo(cx + 1.2, cy - 4.5);
        moon.arcTo(QRectF(cx - 4.8, cy - 4.8, 9.6, 9.6), 75, 210);
        moon.arcTo(QRectF(cx - 1.8, cy - 5.2, 8.2, 8.2), 255, -145);
        moon.closeSubpath();
        p.drawPath(moon);
    } else if (glyph == Glyph::Sun) {
        p.drawEllipse(QPointF(cx, cy), 2.5, 2.5);
        for (int i = 0; i < 8; ++i) {
            const qreal a = i * M_PI / 4.0;
            p.drawLine(QPointF(cx + std::cos(a) * 4.0, cy + std::sin(a) * 4.0),
                       QPointF(cx + std::cos(a) * 5.4, cy + std::sin(a) * 5.4));
        }
    }
}

// Filter chip: optional moon/sun, a label and a dimmer count ("Dark  60").
class IconChip : public QToolButton
{
public:
    explicit IconChip(Glyph glyph, const QString &label, int count, QWidget *parent = nullptr)
        : QToolButton(parent)
        , m_glyph(glyph)
        , m_label(label)
        , m_count(QString::number(count))
    {
        setObjectName("chip");
        setText(label + "  " + m_count);
        setCheckable(true);
        setFocusPolicy(Qt::NoFocus);
    }

    QSize sizeHint() const override
    {
        const QSize base = QToolButton::sizeHint();
        return QSize(base.width() + (m_glyph == Glyph::None ? 4 : 18), base.height());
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

        const QFontMetrics fm = fontMetrics();
        const int textW = fm.horizontalAdvance(m_label);
        const int countW = fm.horizontalAdvance(m_count);
        const int countGap = fm.horizontalAdvance(QLatin1Char(' ')) * 2;
        const int iconW = m_glyph == Glyph::None ? 0 : 12;
        const int gap = m_glyph == Glyph::None ? 0 : 5;
        const int total = iconW + gap + textW + countGap + countW;
        const int startX = (width() - total) / 2;

        if (iconW > 0)
            drawGlyph(p, m_glyph, startX + iconW / 2.0, height() / 2.0);

        const int textX = startX + iconW + gap;
        p.setPen(ink);
        p.drawText(QRect(textX, 0, textW + 2, height()), Qt::AlignVCenter | Qt::AlignLeft, m_label);
        QColor dim = ink;
        dim.setAlpha(165);
        p.setPen(dim);
        p.drawText(QRect(textX + textW + countGap, 0, countW + 2, height()), Qt::AlignVCenter | Qt::AlignLeft,
                   m_count);
    }

private:
    Glyph m_glyph;
    QString m_label;
    QString m_count;
};

// One theme row: "Aa" tile in the theme's own colours, name (+ active badge), six accent dots, dark/light glyph.
class SwatchDelegate : public QStyledItemDelegate
{
public:
    using QStyledItemDelegate::QStyledItemDelegate;

    QSize sizeHint(const QStyleOptionViewItem &, const QModelIndex &) const override
    {
        return {0, 46};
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
        const QColor accent = option.palette.color(QPalette::Highlight);

        painter->save();
        painter->setRenderHint(QPainter::Antialiasing);

        // Row highlight: soft wash for hover, accent ring + wash for the selected row.
        const QRectF row = QRectF(option.rect).adjusted(6, 2, -6, -2);
        if (selected || hovered) {
            QColor wash = selected ? accent : option.palette.color(QPalette::Text);
            wash.setAlpha(selected ? 40 : 18);
            painter->setPen(Qt::NoPen);
            painter->setBrush(wash);
            painter->drawRoundedRect(row, 8, 8);
        }
        if (selected) {
            painter->setPen(QPen(accent, 1.5));
            painter->setBrush(Qt::NoBrush);
            painter->drawRoundedRect(row.adjusted(0.75, 0.75, -0.75, -0.75), 8, 8);
        }

        const qreal cy = row.center().y();

        // "Aa" tile painted with the theme's own background and foreground.
        const QColor tileBg = theme.color("black", option.palette.color(QPalette::Base));
        const QColor tileFg = themeFg(theme);
        const QRectF tile(row.left() + 10, cy - 13, 34, 26);
        QColor tileEdge = tileFg;
        tileEdge.setAlpha(70);
        painter->setPen(QPen(tileEdge, 1));
        painter->setBrush(tileBg);
        painter->drawRoundedRect(tile.adjusted(0.5, 0.5, -0.5, -0.5), 6, 6);
        QFont tileFont = pickerMono();
        tileFont.setBold(true);
        tileFont.setPointSizeF(qMax(7.5, tileFont.pointSizeF() - 1.5));
        painter->setFont(tileFont);
        painter->setPen(tileFg);
        painter->drawText(tile, Qt::AlignCenter, QStringLiteral("Aa"));

        // Dark / light glyph on the far right.
        const QColor dim = option.palette.color(QPalette::PlaceholderText);
        const qreal glyphX = row.right() - 18;
        painter->setPen(QPen(dim, 1.35, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        painter->setBrush(Qt::NoBrush);
        drawGlyph(*painter, theme.dark ? Glyph::Moon : Glyph::Sun, glyphX, cy);

        // Six accent dots.
        const int dot = 10;
        const int dotGap = 5;
        const int dots = int(accentKeys().size());
        const int dotsW = dots * dot + (dots - 1) * dotGap;
        const qreal dotsLeft = glyphX - 14 - dotsW;
        QColor dotEdge = option.palette.color(QPalette::Text);
        dotEdge.setAlpha(45);
        painter->setPen(QPen(dotEdge, 1));
        for (int k = 0; k < dots; ++k) {
            painter->setBrush(theme.color(accentKeys().at(k), QColor(Qt::transparent)));
            painter->drawEllipse(QRectF(dotsLeft + k * (dot + dotGap), cy - dot / 2.0, dot, dot));
        }

        // Name, elided so it never runs into the badge or the dots; "Active" badge follows it.
        const int nameLeft = int(tile.right()) + 12;
        const int nameRight = int(dotsLeft) - 12;
        int badgeW = 0;
        QFont badgeFont = option.font;
        badgeFont.setBold(true);
        badgeFont.setPointSizeF(qMax(7.5, badgeFont.pointSizeF() - 1.5));
        const QFontMetrics badgeFm(badgeFont);
        const QString badgeText = QObject::tr("Active");
        if (isOriginal)
            badgeW = badgeFm.horizontalAdvance(badgeText) + 14;

        QFont font = pickerMono();
        font.setBold(selected || isOriginal);
        const QFontMetrics nameFm(font);
        const int nameMax = qMax(40, nameRight - nameLeft - (isOriginal ? badgeW + 8 : 0));
        const QString elided = nameFm.elidedText(theme.name, Qt::ElideRight, nameMax);
        const int nameW = nameFm.horizontalAdvance(elided);
        painter->setFont(font);
        painter->setPen(option.palette.color(QPalette::Text));
        painter->drawText(QRect(nameLeft, int(row.top()), nameW + 2, int(row.height())),
                          Qt::AlignVCenter | Qt::AlignLeft, elided);

        if (isOriginal) {
            const qreal ph = badgeFm.height() + 4;
            const QRectF pill(nameLeft + nameW + 8, cy - ph / 2.0, badgeW, ph);
            QColor pillBg = accent;
            pillBg.setAlpha(42);
            painter->setPen(Qt::NoPen);
            painter->setBrush(pillBg);
            painter->drawRoundedRect(pill, 5, 5);
            painter->setFont(badgeFont);
            painter->setPen(accent);
            painter->drawText(pill, Qt::AlignCenter, badgeText);
        }

        painter->restore();
    }
};

} // namespace

// Right-hand pane: the highlighted theme as a code sample in its own colours, and its palette.
// Paints with the theme's colours directly, so it never depends on the app palette.
class ThemePreview : public QWidget
{
public:
    explicit ThemePreview(QWidget *parent = nullptr)
        : QWidget(parent)
    {
        setMinimumWidth(300);
    }

    void setTheme(const Theme &theme, bool active)
    {
        m_theme = theme;
        m_active = active;
        update();
    }

protected:
    struct Token
    {
        QString text;
        QColor color;
    };

    void paintEvent(QPaintEvent *) override
    {
        if (m_theme.name.isEmpty())
            return;

        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);

        const Theme &t = m_theme;
        const QColor bg = t.color("black", palette().color(QPalette::Base));
        const QColor fg = themeFg(t);
        const QColor text = palette().color(QPalette::Text);
        const QColor dim = palette().color(QPalette::PlaceholderText);
        const int margin = 16;
        const int w = width() - 2 * margin;
        int y = margin;

        // Title + status line.
        QFont titleFont = pickerMono();
        titleFont.setBold(true);
        titleFont.setPointSizeF(12.0);
        const QFontMetrics titleFm(titleFont);
        const int titleW = w;
        p.setFont(titleFont);
        p.setPen(text);
        p.drawText(QRect(margin, y, titleW, titleFm.height()), Qt::AlignVCenter | Qt::AlignLeft,
                   titleFm.elidedText(t.name, Qt::ElideRight, titleW));
        y += titleFm.height() + 2;

        QFont subFont = font();
        subFont.setPointSizeF(9.0);
        const QFontMetrics subFm(subFont);
        const QString status = m_active ? QObject::tr("Currently active") : QObject::tr("Previewing, not applied yet");
        p.setFont(subFont);
        p.setPen(dim);
        const QString modeLine = (t.dark ? QObject::tr("Dark theme") : QObject::tr("Light theme"))
                                 + QStringLiteral(" · ") + status;
        p.drawText(QRect(margin, y, w, subFm.height()), Qt::AlignVCenter | Qt::AlignLeft,
                   subFm.elidedText(modeLine, Qt::ElideRight, w));
        y += subFm.height() + 12;

        // Code sample, coloured like the app's JSON view (base16 slots, falling back to base30).
        const QColor key = t.c16.value("base0D", t.color("blue", fg));
        const QColor str = t.c16.value("base0B", t.color("green", fg));
        const QColor num = t.c16.value("base09", t.color("orange", fg));
        const QColor kw = t.c16.value("base0E", t.color("purple", fg));
        const QString accentHex = t.color("blue", fg).name();

        auto quoted = [](const QString &s) { return QStringLiteral("\"") + s + QStringLiteral("\""); };
        const QList<QList<Token>> lines = {
            {{QStringLiteral("{"), fg}},
            {{QStringLiteral("  "), fg}, {quoted("name"), key}, {QStringLiteral(": "), fg}, {quoted(t.name), str}, {QStringLiteral(","), fg}},
            {{QStringLiteral("  "), fg}, {quoted("mode"), key}, {QStringLiteral(": "), fg}, {quoted(t.dark ? "dark" : "light"), str}, {QStringLiteral(","), fg}},
            {{QStringLiteral("  "), fg}, {quoted("accent"), key}, {QStringLiteral(": "), fg}, {quoted(accentHex), str}, {QStringLiteral(","), fg}},
            {{QStringLiteral("  "), fg}, {quoted("status"), key}, {QStringLiteral(": "), fg}, {QStringLiteral("200"), num}, {QStringLiteral(","), fg}},
            {{QStringLiteral("  "), fg}, {quoted("ok"), key}, {QStringLiteral(": "), fg}, {QStringLiteral("true"), kw}},
            {{QStringLiteral("}"), fg}},
        };

        QFont codeFont = pickerMono();
        codeFont.setPointSizeF(9.0);
        const QFontMetrics codeFm(codeFont);
        const int lineH = codeFm.height() + 4;
        const int pad = 12;
        const QRectF card(margin, y, w, lineH * lines.size() + 2 * pad);
        p.setPen(QPen(mixColors(bg, fg, 0.22), 1));
        p.setBrush(bg);
        p.drawRoundedRect(card.adjusted(0.5, 0.5, -0.5, -0.5), 10, 10);

        p.save();
        p.setClipRect(card.adjusted(1, 1, -1, -1));
        p.setFont(codeFont);
        qreal ly = card.top() + pad;
        for (const auto &line : lines) {
            qreal lx = card.left() + pad + 2;
            for (const Token &tok : line) {
                p.setPen(tok.color);
                p.drawText(QPointF(lx, ly + 2 + codeFm.ascent()), tok.text);
                lx += codeFm.horizontalAdvance(tok.text);
            }
            ly += lineH;
        }
        p.restore();
        y = int(card.bottom()) + 16;

        // Palette: base colours with hex values, then the six accents.
        QFont hexFont = pickerMono();
        hexFont.setPointSizeF(8.0);
        const QFontMetrics hexFm(hexFont);
        QColor edge = text;
        edge.setAlpha(55);
        const int labelW = qMax(subFm.horizontalAdvance(QObject::tr("Base")),
                                subFm.horizontalAdvance(QObject::tr("Accents")));
        const int nAccents = int(accentKeys().size());
        const int accentsW = nAccents * 30 + (nAccents - 1) * 6;
        // Swatches sit against the right edge; never closer than 12px to the row labels.
        const qreal swatchX = qMax<qreal>(margin + labelW + 12, width() - margin - accentsW);
        const int rowH = 26;

        auto label = [&](int rowY, const QString &s) {
            p.setFont(subFont);
            p.setPen(dim);
            p.drawText(QRect(margin, rowY, labelW, rowH), Qt::AlignVCenter | Qt::AlignLeft, s);
        };
        auto swatch = [&](const QRectF &r, const QColor &c) {
            p.setPen(QPen(edge, 1));
            p.setBrush(c);
            p.drawRoundedRect(r.adjusted(0.5, 0.5, -0.5, -0.5), 7, 7);
        };

        label(y, QObject::tr("Base"));
        qreal x = swatchX;
        for (const QColor &c : {bg, fg}) {
            const QString hex = c.name();
            swatch(QRectF(x, y, rowH, rowH), c);
            const int hexW = hexFm.horizontalAdvance(hex);
            p.setFont(hexFont);
            p.setPen(text);
            p.drawText(QRect(int(x) + rowH + 8, y, hexW + 2, rowH), Qt::AlignVCenter | Qt::AlignLeft, hex);
            x += rowH + 8 + hexW + 18;
        }
        y += rowH + 10;

        label(y, QObject::tr("Accents"));
        x = swatchX;
        for (const QString &k : accentKeys()) {
            swatch(QRectF(x, y, 30, rowH), t.color(k, QColor(Qt::transparent)));
            x += 30 + 6;
        }
    }

private:
    Theme m_theme;
    bool m_active = false;
};

ThemePicker::ThemePicker(QWidget *parent)
    : QDialog(parent, Qt::Popup | Qt::FramelessWindowHint)
    , m_original(ThemeManager::instance().current())
{
    setModal(true);
    setAttribute(Qt::WA_DeleteOnClose, false);
    setAttribute(Qt::WA_TranslucentBackground);
    resize(748, 500);

    // Fixed font for the whole dialog (children inherit it), independent of the app font settings.
    QFont base = font();
    base.setPointSizeF(kPickerPt);
    base.setWeight(QFont::Normal);
    setFont(base);

    const auto &themes = ThemeManager::instance().all();
    int darkCount = 0;
    for (const Theme &theme : themes) {
        if (theme.dark)
            ++darkCount;
    }
    const int total = int(themes.size());

    m_search = new QLineEdit;
    m_search->setObjectName("filter");
    m_search->setPlaceholderText(tr("Search themes…"));
    m_search->setClearButtonEnabled(true);
    m_search->setFont(pickerMono());
    m_search->installEventFilter(this);

    m_count = new QLabel;
    m_count->setObjectName("meta");
    m_count->setFont(pickerMono());
    m_count->setAlignment(Qt::AlignCenter);
    m_count->setMinimumWidth(96);
    m_count->setStyleSheet(
        "QLabel#meta { background: palette(alternate-base); border: 1px solid palette(mid); "
        "border-radius: 6px; padding: 4px 10px; }");

    QList<QWidget *> monoWidgets{m_search, m_count};

    m_preview = new ThemePreview;

    m_chips = new QButtonGroup(this);
    m_chips->setExclusive(true);
    auto *chipRow = new QHBoxLayout;
    chipRow->setContentsMargins(14, 2, 14, 10);
    chipRow->setSpacing(6);

    auto *allChip = new IconChip(Glyph::None, tr("All"), total);
    allChip->setToolTip(tr("All themes"));
    allChip->setChecked(true);

    auto *darkChip = new IconChip(Glyph::Moon, tr("Dark"), darkCount);
    darkChip->setToolTip(tr("Dark themes"));

    auto *lightChip = new IconChip(Glyph::Sun, tr("Light"), total - darkCount);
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
    m_list->setFixedWidth(430);
    new KineticScroll(m_list);

    auto *searchRow = new QHBoxLayout;
    searchRow->setContentsMargins(14, 12, 14, 10);
    searchRow->setSpacing(10);
    searchRow->addWidget(m_search, 1);
    searchRow->addWidget(m_count);

    auto makeDivider = [](QFrame::Shape shape) {
        auto *div = new QFrame;
        div->setFrameShape(shape);
        if (shape == QFrame::HLine)
            div->setFixedHeight(1);
        else
            div->setFixedWidth(1);
        div->setStyleSheet("background: palette(mid); border: none;");
        return div;
    };

    auto *body = new QHBoxLayout;
    body->setContentsMargins(0, 0, 0, 0);
    body->setSpacing(0);
    body->addWidget(m_list);
    body->addWidget(makeDivider(QFrame::VLine));
    body->addWidget(m_preview, 1);

    // Footer: key caps on the left, Cancel / Apply on the right.
    auto *footer = new QHBoxLayout;
    footer->setContentsMargins(14, 10, 14, 10);
    footer->setSpacing(6);
    auto addKey = [&](const QString &key, const QString &what) {
        auto *cap = new QLabel(key);
        cap->setObjectName("keycap");
        cap->setFont(pickerMono());
        monoWidgets.append(cap);
        cap->setStyleSheet(
            "QLabel#keycap { background: palette(alternate-base); border: 1px solid palette(mid); "
            "border-radius: 5px; padding: 1px 6px; }");
        auto *desc = new QLabel(what);
        desc->setObjectName("meta");
        footer->addWidget(cap);
        footer->addWidget(desc);
        footer->addSpacing(10);
    };
    addKey(QStringLiteral("Tab"), tr("Filter"));
    footer->addStretch(1);

    auto *cancel = new QPushButton(tr("Cancel"));
    cancel->setFocusPolicy(Qt::NoFocus);
    cancel->setAutoDefault(false);
    connect(cancel, &QPushButton::clicked, this, &ThemePicker::reject);

    m_apply = new QPushButton(tr("Apply theme"));
    m_apply->setObjectName("applyTheme");
    m_apply->setFocusPolicy(Qt::NoFocus);
    m_apply->setAutoDefault(false);
    m_apply->setStyleSheet(
        "QPushButton#applyTheme { background: palette(highlight); color: palette(highlighted-text); "
        "border: none; border-radius: 6px; padding: 6px 18px; }"
        "QPushButton#applyTheme:disabled { background: palette(alternate-base); color: palette(window-text); "
        "border: 1px solid palette(mid); }");
    connect(m_apply, &QPushButton::clicked, this, &ThemePicker::accept);
    footer->addWidget(cancel);
    footer->addWidget(m_apply);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(1, 1, 1, 1);
    layout->setSpacing(0);
    layout->addLayout(searchRow);
    layout->addLayout(chipRow);
    layout->addWidget(makeDivider(QFrame::HLine));
    layout->addLayout(body, 1);
    layout->addWidget(makeDivider(QFrame::HLine));
    layout->addLayout(footer);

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
        showTheme(i);
        updateCount();
    });
    // A click previews (the row is already highlighted); double-click, Enter or "Apply theme" commits.
    connect(m_list, &QListWidget::itemDoubleClicked, this, [this] { accept(); });

    // Give every child an explicit font: a font set on the widget itself beats the per-class fonts the
    // platform theme and the app-wide font setting put on buttons, labels and tool buttons.
    const auto children = findChildren<QWidget *>();
    for (QWidget *w : children) {
        if (!monoWidgets.contains(w))
            w->setFont(base);
    }
    for (QWidget *w : monoWidgets)
        w->setFont(pickerMono());

    refill();
    m_search->setFocus();
    qApp->installEventFilter(this);

    if (parent)
        move(parent->mapToGlobal(parent->rect().center()) - rect().center());
}

void ThemePicker::showTheme(int themeIndex)
{
    const auto &themes = ThemeManager::instance().all();
    if (themeIndex < 0 || themeIndex >= themes.size())
        return;
    const Theme &theme = themes.at(themeIndex);
    const bool same = theme.name == m_original.name;
    m_preview->setTheme(theme, same);
    m_apply->setText(same ? tr("Applied") : tr("Apply theme"));
    m_apply->setEnabled(!same);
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

    if (m_list->count() > 0)
        m_list->setCurrentRow(needle.isEmpty() && currentRow >= 0 ? currentRow : 0);
    updateCount();
}

// "12 / 98": position of the highlighted row within the rows currently shown.
void ThemePicker::updateCount()
{
    const int n = m_list->count();
    m_count->setText(QStringLiteral("%1 / %2").arg(n > 0 ? m_list->currentRow() + 1 : 0).arg(n));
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

void ThemePicker::showEvent(QShowEvent *event)
{
    // Blur the app behind the picker. The blur is on the live window content, so the theme preview
    // you get while arrowing through the list stays visible, just softened.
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

void ThemePicker::hideEvent(QHideEvent *event)
{
    if (m_blurTarget) {
        m_blurTarget->setGraphicsEffect(nullptr);
        m_blurTarget = nullptr;
    }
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
