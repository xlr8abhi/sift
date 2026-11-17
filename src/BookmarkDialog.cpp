#include "BookmarkDialog.h"
#include "Theme.h"
#include "AppFont.h"

#include <QDialogButtonBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

BookmarkDialog::BookmarkDialog(const QString &method, const QString &url,
                               const QString &currentDesc, bool isExisting,
                               QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(isExisting ? tr("Edit Bookmark") : tr("Bookmark Request"));
    setModal(true);
    setFixedWidth(420);

    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(18, 18, 18, 18);
    mainLayout->setSpacing(12);

    auto *titleLabel = new QLabel(isExisting ? tr("Edit Bookmark") : tr("Bookmark Request"), this);
    QFont titleFont = font();
    titleFont.setBold(true);
    titleFont.setPointSizeF(titleFont.pointSizeF() + 2);
    titleLabel->setFont(titleFont);
    mainLayout->addWidget(titleLabel);

    // Method badge + URL preview
    auto *previewRow = new QHBoxLayout;
    previewRow->setSpacing(8);

    auto *badge = new QLabel(method, this);
    badge->setFont(AppFont::mono());
    QColor mc = methodColor(method);
    badge->setStyleSheet(QString("QLabel { color: %1; font-weight: bold; background: %2; padding: 2px 6px; border-radius: 4px; }")
                             .arg(mc.name(), mc.name() + "22"));
    previewRow->addWidget(badge);

    auto *urlLabel = new QLabel(url, this);
    urlLabel->setFont(AppFont::mono());
    urlLabel->setObjectName("meta");
    urlLabel->setWordWrap(false);
    urlLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
    previewRow->addWidget(urlLabel, 1);
    mainLayout->addLayout(previewRow);

    // Description prompt
    auto *promptLabel = new QLabel(tr("Description (optional, max 30 characters):"), this);
    mainLayout->addWidget(promptLabel);

    m_descEdit = new QLineEdit(this);
    m_descEdit->setMaxLength(30);
    m_descEdit->setPlaceholderText(tr("e.g. User login, List orders"));
    m_descEdit->setText(currentDesc);
    m_descEdit->selectAll();
    mainLayout->addWidget(m_descEdit);

    // Character counter
    auto *charCount = new QLabel(this);
    charCount->setObjectName("meta");
    auto updateCounter = [this, charCount] {
        charCount->setText(QString("%1 / 30").arg(m_descEdit->text().size()));
    };
    updateCounter();
    connect(m_descEdit, &QLineEdit::textChanged, this, updateCounter);
    mainLayout->addWidget(charCount, 0, Qt::AlignRight);

    // Buttons
    auto *buttonRow = new QHBoxLayout;
    buttonRow->setSpacing(8);

    if (isExisting) {
        auto *removeBtn = new QPushButton(tr("Remove Bookmark"), this);
        removeBtn->setStyleSheet("QPushButton { color: #f85149; background: transparent; border: 1px solid #f8514944; border-radius: 4px; padding: 5px 12px; } "
                                "QPushButton:hover { background: #f8514922; }");
        connect(removeBtn, &QPushButton::clicked, this, [this] {
            m_action = Result::Removed;
            accept();
        });
        buttonRow->addWidget(removeBtn);
    }

    buttonRow->addStretch(1);

    auto *cancelBtn = new QPushButton(tr("Cancel"), this);
    connect(cancelBtn, &QPushButton::clicked, this, [this] {
        m_action = Result::Cancelled;
        reject();
    });
    buttonRow->addWidget(cancelBtn);

    auto *saveBtn = new QPushButton(isExisting ? tr("Save") : tr("Bookmark"), this);
    saveBtn->setDefault(true);
    connect(saveBtn, &QPushButton::clicked, this, [this] {
        m_action = Result::Saved;
        accept();
    });
    buttonRow->addWidget(saveBtn);

    mainLayout->addLayout(buttonRow);

    m_descEdit->setFocus();
}

QString BookmarkDialog::description() const
{
    return m_descEdit ? m_descEdit->text().trimmed() : QString();
}
