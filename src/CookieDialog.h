#pragma once

#include <QDialog>
#include <QNetworkCookie>
#include <QPointer>
#include <QString>

class QCheckBox;
class QLabel;
class QLineEdit;
class QPlainTextEdit;

class CookieDialog : public QDialog
{
    Q_OBJECT

public:
    enum class Result { Cancelled, Saved, Removed };

    // Add mode: pass an empty QNetworkCookie and optional defaultDomain.
    // Edit mode: pass the existing cookie with isExisting = true.
    explicit CookieDialog(const QNetworkCookie &initial = QNetworkCookie(),
                          bool isExisting = false,
                          const QString &defaultDomain = QString(),
                          QWidget *parent = nullptr);

    int exec() override;
    QNetworkCookie cookie() const;
    Result actionResult() const { return m_action; }

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;
    void paintEvent(QPaintEvent *event) override;
    void showEvent(QShowEvent *event) override;
    void hideEvent(QHideEvent *event) override;

private:
    void trySave();

    QLineEdit *m_nameEdit = nullptr;
    QPlainTextEdit *m_valueEdit = nullptr;
    QLineEdit *m_domainEdit = nullptr;
    QLineEdit *m_pathEdit = nullptr;
    QLineEdit *m_expiresEdit = nullptr;
    QCheckBox *m_httpOnly = nullptr;
    QCheckBox *m_secure = nullptr;
    QLabel *m_errorLabel = nullptr;
    QPointer<QWidget> m_blurTarget;
    Result m_action = Result::Cancelled;
};
