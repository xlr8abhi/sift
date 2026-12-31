#include "CookieDialog.h"
#include "AppFont.h"

#include <QApplication>
#include <QCheckBox>
#include <QDateTime>
#include <QEvent>
#include <QEventLoop>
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
#include <QPlainTextEdit>
#include <QPushButton>
#include <QVBoxLayout>
#include <QWindow>

namespace {

QColor withAlpha(QColor c, int alpha)
{
    c.setAlpha(alpha);
    return c;
}

class CookieTile : public QWidget
{
public:
    explicit CookieTile(QWidget *parent = nullptr)
        : QWidget(parent)
    {
        setFixedSize(28, 28);
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);
        p.scale(width() / 40.0, height() / 40.0);
        const QColor accent = palette().color(QPalette::Highlight);
        p.setPen(Qt::NoPen);
        p.setBrush(withAlpha(accent, 40));
        p.drawRoundedRect(QRectF(0, 0, 40, 40), 12, 12);

        p.setPen(QPen(accent, 2.2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.setBrush(Qt::NoBrush);
        p.drawEllipse(QPointF(20, 20), 9.5, 9.5);
        p.setBrush(accent);
        p.setPen(Qt::NoPen);
        p.drawEllipse(QPointF(16.5, 16.5), 1.5, 1.5);
        p.drawEllipse(QPointF(23.5, 18.0), 1.3, 1.3);
        p.drawEllipse(QPointF(18.5, 24.0), 1.5, 1.5);
    }
};

QIcon trashIcon(const QColor &color)
{
    QPixmap pm(32, 32);
    pm.fill(Qt::transparent);
    pm.setDevicePixelRatio(2.0);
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

QLabel *fieldLabel(const QString &text, QWidget *parent)
{
    auto *label = new QLabel(text, parent);
    label->setObjectName("meta");
    return label;
}

} // namespace

CookieDialog::CookieDialog(const QNetworkCookie &initial,
                           bool isExisting,
                           const QString &defaultDomain,
                           QWidget *parent)
    : QDialog(parent, Qt::Dialog | Qt::FramelessWindowHint)
{
    setWindowTitle(isExisting ? tr("Edit Cookie") : tr("Add Cookie"));
    setWindowModality(Qt::NonModal);
    setAttribute(Qt::WA_TranslucentBackground);
    setFixedWidth(480);

    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(17, 17, 17, 17);
    mainLayout->setSpacing(12);

    // Header
    auto *header = new QHBoxLayout;
    header->setSpacing(10);
    header->addWidget(new CookieTile(this));
    auto *title = new QLabel(isExisting ? tr("Edit cookie") : tr("Add cookie"), this);
    QFont tf = font();
    tf.setBold(true);
    tf.setPointSizeF(tf.pointSizeF() + 1.5);
    title->setFont(tf);
    header->addWidget(title);
    header->addStretch(1);
    mainLayout->addLayout(header);

    const QString fieldStyle = QStringLiteral(
        "QLineEdit, QPlainTextEdit { background: palette(alternate-base); "
        "border: 1px solid palette(mid); border-radius: 8px; padding: 6px 10px; }"
        "QLineEdit:focus, QPlainTextEdit:focus { border-color: palette(highlight); }");

    // Name
    auto *nameCol = new QVBoxLayout;
    nameCol->setSpacing(4);
    nameCol->addWidget(fieldLabel(tr("Name"), this));
    m_nameEdit = new QLineEdit(this);
    m_nameEdit->setFont(AppFont::mono());
    m_nameEdit->setPlaceholderText(QStringLiteral("access_token"));
    m_nameEdit->setText(QString::fromUtf8(initial.name()));
    m_nameEdit->setStyleSheet(fieldStyle);
    nameCol->addWidget(m_nameEdit);
    mainLayout->addLayout(nameCol);

    // Value (multiline so JWTs and long session tokens are easy to inspect & edit)
    auto *valCol = new QVBoxLayout;
    valCol->setSpacing(4);
    valCol->addWidget(fieldLabel(tr("Value"), this));
    m_valueEdit = new QPlainTextEdit(this);
    m_valueEdit->setFont(AppFont::mono());
    m_valueEdit->setPlaceholderText(tr("Cookie value"));
    m_valueEdit->setPlainText(QString::fromUtf8(initial.value()));
    m_valueEdit->setTabChangesFocus(true);
    m_valueEdit->setFixedHeight(76);
    m_valueEdit->setStyleSheet(fieldStyle);
    valCol->addWidget(m_valueEdit);
    mainLayout->addLayout(valCol);

    // Domain + Path row
    auto *dpRow = new QHBoxLayout;
    dpRow->setSpacing(10);

    auto *domCol = new QVBoxLayout;
    domCol->setSpacing(4);
    domCol->addWidget(fieldLabel(tr("Domain"), this));
    m_domainEdit = new QLineEdit(this);
    m_domainEdit->setFont(AppFont::mono());
    m_domainEdit->setPlaceholderText(QStringLiteral("localhost"));
    const QString initialDomain = initial.domain().isEmpty() ? defaultDomain : initial.domain();
    m_domainEdit->setText(initialDomain);
    m_domainEdit->setStyleSheet(fieldStyle);
    domCol->addWidget(m_domainEdit);
    dpRow->addLayout(domCol, 2);

    auto *pathCol = new QVBoxLayout;
    pathCol->setSpacing(4);
    pathCol->addWidget(fieldLabel(tr("Path"), this));
    m_pathEdit = new QLineEdit(this);
    m_pathEdit->setFont(AppFont::mono());
    m_pathEdit->setPlaceholderText(QStringLiteral("/"));
    m_pathEdit->setText(initial.path().isEmpty() ? QStringLiteral("/") : initial.path());
    m_pathEdit->setStyleSheet(fieldStyle);
    pathCol->addWidget(m_pathEdit);
    dpRow->addLayout(pathCol, 1);

    mainLayout->addLayout(dpRow);

    // Expires
    auto *expCol = new QVBoxLayout;
    expCol->setSpacing(4);
    expCol->addWidget(fieldLabel(tr("Expires (ISO 8601 UTC, blank for session)"), this));
    m_expiresEdit = new QLineEdit(this);
    m_expiresEdit->setFont(AppFont::mono());
    m_expiresEdit->setPlaceholderText(QStringLiteral("2027-01-31T00:00:00Z"));
    if (initial.expirationDate().isValid())
        m_expiresEdit->setText(initial.expirationDate().toUTC().toString(Qt::ISODate));
    m_expiresEdit->setStyleSheet(fieldStyle);
    expCol->addWidget(m_expiresEdit);
    mainLayout->addLayout(expCol);

    // Flags
    auto *flagsRow = new QHBoxLayout;
    flagsRow->setSpacing(16);
    m_httpOnly = new QCheckBox(tr("HttpOnly"), this);
    m_httpOnly->setChecked(initial.isHttpOnly());
    m_secure = new QCheckBox(tr("Secure"), this);
    m_secure->setChecked(initial.isSecure());
    flagsRow->addWidget(m_httpOnly);
    flagsRow->addWidget(m_secure);
    flagsRow->addStretch(1);
    mainLayout->addLayout(flagsRow);

    // Inline error label
    m_errorLabel = new QLabel(this);
    m_errorLabel->setStyleSheet(QStringLiteral("QLabel { color: #ff8a96; }"));
    m_errorLabel->hide();
    mainLayout->addWidget(m_errorLabel);

    // Buttons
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
    cancelBtn->setObjectName("ckCancel");
    cancelBtn->setStyleSheet("QPushButton#ckCancel { background: transparent; border-radius: 8px; padding: 6px 18px; }");
    connect(cancelBtn, &QPushButton::clicked, this, [this] {
        m_action = Result::Cancelled;
        reject();
    });
    buttonRow->addWidget(cancelBtn);

    auto *saveBtn = new QPushButton((isExisting ? tr("Save") : tr("Add cookie")), this);
    saveBtn->setObjectName("ckPrimary");
    saveBtn->setStyleSheet(
        "QPushButton#ckPrimary { background: palette(highlight); color: palette(highlighted-text); border: none; "
        "border-radius: 8px; padding: 6px 18px; }");
    saveBtn->setDefault(true);
    connect(saveBtn, &QPushButton::clicked, this, &CookieDialog::trySave);
    buttonRow->addWidget(saveBtn);

    mainLayout->addLayout(buttonRow);

    if (isExisting)
        m_valueEdit->setFocus();
    else
        m_nameEdit->setFocus();

    qApp->installEventFilter(this);

    if (parent) {
        QWidget *win = parent->window();
        adjustSize();
        move(win->mapToGlobal(win->rect().center()) - rect().center());
    }
}

void CookieDialog::trySave()
{
    const QString name = m_nameEdit->text().trimmed();
    if (name.isEmpty()) {
        m_errorLabel->setText(tr("Cookie name is required."));
        m_errorLabel->show();
        m_nameEdit->setFocus();
        return;
    }

    const QString domain = m_domainEdit->text().trimmed();
    if (domain.isEmpty()) {
        m_errorLabel->setText(tr("Domain is required (for example: localhost)."));
        m_errorLabel->show();
        m_domainEdit->setFocus();
        return;
    }

    const QString expStr = m_expiresEdit->text().trimmed();
    if (!expStr.isEmpty()) {
        const QDateTime dt = QDateTime::fromString(expStr, Qt::ISODate);
        if (!dt.isValid()) {
            m_errorLabel->setText(tr("Invalid expiry date. Use ISO 8601 (e.g. 2027-01-31T00:00:00Z) or leave blank."));
            m_errorLabel->show();
            m_expiresEdit->setFocus();
            return;
        }
    }

    m_errorLabel->hide();
    m_action = Result::Saved;
    accept();
}

QNetworkCookie CookieDialog::cookie() const
{
    QString val = m_valueEdit->toPlainText();
    val.remove(QLatin1Char('\r'));
    val.remove(QLatin1Char('\n'));

    QNetworkCookie c(m_nameEdit->text().trimmed().toUtf8(), val.toUtf8());
    c.setDomain(m_domainEdit->text().trimmed().toLower());
    const QString path = m_pathEdit->text().trimmed();
    c.setPath(path.isEmpty() ? QStringLiteral("/") : path);
    c.setHttpOnly(m_httpOnly->isChecked());
    c.setSecure(m_secure->isChecked());

    const QString expStr = m_expiresEdit->text().trimmed();
    if (!expStr.isEmpty()) {
        const QDateTime dt = QDateTime::fromString(expStr, Qt::ISODate);
        if (dt.isValid())
            c.setExpirationDate(dt.toUTC());
    }
    return c;
}

int CookieDialog::exec()
{
    setWindowModality(Qt::NonModal);
    show();
    QEventLoop loop;
    connect(this, &QDialog::finished, &loop, &QEventLoop::quit);
    loop.exec();
    return result();
}

bool CookieDialog::eventFilter(QObject *watched, QEvent *event)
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
    return QDialog::eventFilter(watched, event);
}

void CookieDialog::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    const QRectF bounds = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
    painter.setBrush(palette().color(QPalette::Window));
    painter.setPen(QPen(palette().color(QPalette::Mid), 1));
    painter.drawRoundedRect(bounds, 14, 14);
}

void CookieDialog::showEvent(QShowEvent *event)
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

void CookieDialog::hideEvent(QHideEvent *event)
{
    if (m_blurTarget) {
        m_blurTarget->setGraphicsEffect(nullptr);
        m_blurTarget = nullptr;
    }
    QDialog::hideEvent(event);
}
