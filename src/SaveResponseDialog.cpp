#include "SaveResponseDialog.h"
#include "AppFont.h"
#include "Theme.h"

#include <QApplication>
#include <QCheckBox>
#include <QClipboard>
#include <QDir>
#include <QEventLoop>
#include <QFileDialog>
#include <QFileInfo>
#include <QGraphicsBlurEffect>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QMainWindow>
#include <QPainter>
#include <QPushButton>
#include <QVBoxLayout>
#include <QWindow>

namespace {

QString expandHome(QString path)
{
    if (path == "~")
        return QDir::homePath();
    if (path.startsWith("~/"))
        return QDir::homePath() + path.mid(1);
    return path;
}

}

SaveResponseDialog::SaveResponseDialog(const QString &defaultDir, const QString &defaultFileName,
                                       bool defaultUnformatted, QWidget *parent)
    : QDialog(parent, Qt::Dialog | Qt::FramelessWindowHint)
    , m_defaultFileName(defaultFileName)
{
    setWindowTitle(tr("Save Response"));
    setWindowModality(Qt::NonModal);
    setAttribute(Qt::WA_TranslucentBackground);
    setFixedWidth(480);

    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(18, 18, 18, 18);
    mainLayout->setSpacing(10);

    auto *titleLabel = new QLabel(tr("Save Response"), this);
    QFont titleFont = font();
    titleFont.setBold(true);
    titleFont.setPointSizeF(titleFont.pointSizeF() + 2);
    titleLabel->setFont(titleFont);
    mainLayout->addWidget(titleLabel);

    auto *pathLabel = new QLabel(tr("Save as:"), this);
    pathLabel->setObjectName("fieldLabel");
    mainLayout->addWidget(pathLabel);

    const int dot = defaultFileName.lastIndexOf('.');
    const QString rawFileName = dot > 0
        ? defaultFileName.left(dot) + "_raw" + defaultFileName.mid(dot)
        : defaultFileName + "_raw";
    m_formattedDefaultPath = QDir(defaultDir).filePath(defaultFileName);
    m_rawDefaultPath = QDir(defaultDir).filePath(rawFileName);
    m_lastFileName = defaultUnformatted ? rawFileName : defaultFileName;

    auto *pathRow = new QHBoxLayout;
    pathRow->setSpacing(8);
    m_pathEdit = new QLineEdit(this);
    m_pathEdit->setFont(AppFont::mono());
    m_pathEdit->setText(defaultUnformatted ? m_rawDefaultPath : m_formattedDefaultPath);
    m_pathEdit->setPlaceholderText(QDir(QDir::homePath()).filePath(defaultFileName));
    m_pathEdit->installEventFilter(this);
    auto *browseBtn = new QPushButton(tr("Pick"), this);
    browseBtn->setAutoDefault(false);
    connect(browseBtn, &QPushButton::clicked, this, &SaveResponseDialog::browseFile);
    pathRow->addWidget(m_pathEdit, 1);
    pathRow->addWidget(browseBtn);
    mainLayout->addLayout(pathRow);

    m_unformattedCheck = new QCheckBox(tr("Raw"), this);
    m_unformattedCheck->setChecked(defaultUnformatted);
    connect(m_unformattedCheck, &QCheckBox::toggled, this, [this](bool checked) {
        if (!m_pathEditedByUser) {
            const QString nextPath = checked ? m_rawDefaultPath : m_formattedDefaultPath;
            m_lastFileName = QFileInfo(nextPath).fileName();
            m_pathEdit->setText(nextPath);
            m_pathEdit->setFocus();
            m_pathEdit->selectAll();
        }
    });
    mainLayout->addWidget(m_unformattedCheck);

    m_errorLabel = new QLabel(this);
    m_errorLabel->setWordWrap(true);
    m_errorLabel->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Minimum);
    m_errorLabel->setVisible(false);
    m_errorLabel->setStyleSheet(QString("QLabel { color: %1; }").arg(ThemeManager::instance().colors().err.name()));
    mainLayout->addWidget(m_errorLabel);

    auto *buttonRow = new QHBoxLayout;
    buttonRow->setSpacing(8);
    buttonRow->addStretch(1);

    auto *cancelBtn = new QPushButton(tr("Cancel"), this);
    cancelBtn->setAutoDefault(false);
    connect(cancelBtn, &QPushButton::clicked, this, &QDialog::reject);

    m_saveBtn = new QPushButton(tr("Save"), this);
    m_saveBtn->setDefault(true);
    connect(m_saveBtn, &QPushButton::clicked, this, &SaveResponseDialog::onSaveClicked);

    buttonRow->addWidget(cancelBtn);
    buttonRow->addWidget(m_saveBtn);
    mainLayout->addLayout(buttonRow);

    connect(m_pathEdit, &QLineEdit::textEdited, this, [this](const QString &text) {
        const bool pasted = m_justPasted || text.trimmed() == QApplication::clipboard()->text().trimmed();
        m_justPasted = false;
        m_pathEditedByUser = true;

        if (pasted && !m_lastFileName.isEmpty()) {
            const QString trimmed = text.trimmed();
            const QString expanded = expandHome(trimmed);
            const QFileInfo info(QDir::cleanPath(expanded));
            if ((info.exists() && info.isDir()) || trimmed.endsWith('/')) {
                const QString baseDir = expanded.endsWith('/') && expanded.size() > 1
                    ? expanded.left(expanded.size() - 1)
                    : expanded;
                const QString combined = QDir(baseDir).filePath(m_lastFileName);
                m_pathEdit->setText(combined);
                const int slash = combined.lastIndexOf('/');
                const int nameStart = slash + 1;
                const int dot = m_lastFileName.lastIndexOf('.');
                const int selLen = dot > 0 ? dot : m_lastFileName.size();
                m_pathEdit->setSelection(nameStart, selLen);
                return;
            }
        }

        const QString expanded = expandHome(text.trimmed());
        const QFileInfo info(QDir::cleanPath(expanded));
        if (!text.trimmed().endsWith('/') && !(info.exists() && info.isDir())) {
            const QString fname = info.fileName();
            if (!fname.isEmpty() && fname != "." && fname != "..")
                m_lastFileName = fname;
        }
    });
    connect(m_pathEdit, &QLineEdit::textChanged, this, [this] {
        if (!m_pendingOverwrite.isEmpty()) {
            m_pendingOverwrite.clear();
            m_saveBtn->setText(tr("Save"));
            m_saveBtn->setStyleSheet(QString());
        }
        if (m_errorLabel->isVisible()) {
            m_errorLabel->setVisible(false);
            adjustSize();
        }
    });

    m_pathEdit->setFocus();
    m_pathEdit->selectAll();
    qApp->installEventFilter(this);

    if (parent) {
        QWidget *win = parent->window();
        adjustSize();
        move(win->mapToGlobal(win->rect().center()) - rect().center());
    }
}

int SaveResponseDialog::exec()
{
    setWindowModality(Qt::NonModal);
    show();
    QEventLoop loop;
    connect(this, &QDialog::finished, &loop, &QEventLoop::quit);
    loop.exec();
    return result();
}

bool SaveResponseDialog::eventFilter(QObject *watched, QEvent *event)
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

    if (watched == m_pathEdit && event->type() == QEvent::KeyPress) {
        auto *ke = static_cast<QKeyEvent *>(event);
        if (ke->matches(QKeySequence::Paste)
            || ((ke->modifiers() & (Qt::ControlModifier | Qt::ShiftModifier)) == (Qt::ControlModifier | Qt::ShiftModifier)
                && ke->key() == Qt::Key_V)) {
            m_justPasted = true;
        }
    } else if (watched == m_pathEdit && event->type() == QEvent::MouseButtonRelease) {
        auto *me = static_cast<QMouseEvent *>(event);
        if (me->button() == Qt::MiddleButton)
            m_justPasted = true;
    }
    return QDialog::eventFilter(watched, event);
}

void SaveResponseDialog::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    const QRectF bounds = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
    painter.setBrush(palette().color(QPalette::Window));
    painter.setPen(QPen(palette().color(QPalette::Mid), 1));
    painter.drawRoundedRect(bounds, 10, 10);
}

void SaveResponseDialog::showEvent(QShowEvent *event)
{
    // Blur the app behind the dialog (same effect as the theme picker).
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

void SaveResponseDialog::hideEvent(QHideEvent *event)
{
    if (m_blurTarget) {
        m_blurTarget->setGraphicsEffect(nullptr);
        m_blurTarget = nullptr;
    }
    QDialog::hideEvent(event);
}

bool SaveResponseDialog::unformatted() const
{
    return m_unformattedCheck->isChecked();
}

void SaveResponseDialog::browseFile()
{
    const QString start = expandHome(m_pathEdit->text().trimmed());
    const QString path = QFileDialog::getSaveFileName(
        this, tr("Save response as"), start.isEmpty() ? QDir::homePath() : start,
        QString(), nullptr, QFileDialog::DontConfirmOverwrite);
    if (!path.isEmpty()) {
        m_pathEditedByUser = true;
        m_pathEdit->setText(path);
        if (m_errorLabel->isVisible()) {
            m_errorLabel->setVisible(false);
            adjustSize();
        }
    }
}

void SaveResponseDialog::onSaveClicked()
{
    auto showError = [this](const QString &msg) {
        m_errorLabel->setText(msg);
        m_errorLabel->setVisible(true);
        adjustSize();
        m_pathEdit->setFocus();
        m_pathEdit->selectAll();
    };

    if (m_errorLabel->isVisible()) {
        m_errorLabel->setVisible(false);
        adjustSize();
    }

    const QString rawPath = expandHome(m_pathEdit->text().trimmed());
    if (rawPath.isEmpty()) {
        showError(tr("Please enter a path."));
        return;
    }

    const QString cleaned = QDir::cleanPath(rawPath);
    const QFileInfo info(cleaned);
    if (rawPath.endsWith('/')) {
        if (!info.exists()) {
            showError(tr("Folder does not exist."));
            return;
        }
        showError(tr("Please enter a file name."));
        return;
    }
    if (info.exists() && info.isDir()) {
        showError(tr("Please enter a file name."));
        return;
    }

    const QFileInfo parentInfo(info.path());
    if (!parentInfo.exists()) {
        showError(tr("Folder does not exist."));
        return;
    }
    if (!parentInfo.isDir()) {
        showError(tr("Parent path is a file, not a folder."));
        return;
    }
    const QString fileName = info.fileName();
    if (fileName.isEmpty() || fileName == "." || fileName == "..") {
        showError(tr("Please enter a valid file name."));
        return;
    }
    const QString target = QDir(parentInfo.absoluteFilePath()).filePath(fileName);

    if (QFileInfo::exists(target) && m_pendingOverwrite != target) {
        m_pendingOverwrite = target;
        m_saveBtn->setText(tr("Overwrite"));
        const QColor err = ThemeManager::instance().colors().err;
        QColor bg = err;
        bg.setAlpha(36);
        QColor hover = err;
        hover.setAlpha(64);
        QColor border = err;
        border.setAlpha(150);
        m_saveBtn->setStyleSheet(QString(
            "QPushButton { color: %1; background: %2; border: 1px solid %3; border-radius: 6px; padding: 5px 14px; font-weight: bold; } "
            "QPushButton:hover { background: %4; }")
            .arg(err.name(), bg.name(QColor::HexArgb), border.name(QColor::HexArgb), hover.name(QColor::HexArgb)));
        m_errorLabel->setText(tr("File already exists. Press Overwrite to replace it."));
        m_errorLabel->setVisible(true);
        adjustSize();
        m_saveBtn->setFocus();
        return;
    }

    m_resolvedDir = QFileInfo(target).absolutePath();
    m_resolvedPath = target;
    accept();
}
