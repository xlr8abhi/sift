#pragma once

#include <QDialog>
#include <QPointer>
#include <QString>

class QFrame;
class QLineEdit;
class QPushButton;

class BookmarkDialog : public QDialog
{
    Q_OBJECT

public:
    enum class Result { Cancelled, Saved, Removed };

    explicit BookmarkDialog(const QString &method, const QString &url,
                            const QString &currentDesc = QString(),
                            bool isExisting = false,
                            QWidget *parent = nullptr);

    int exec() override;
    QString description() const;
    Result actionResult() const { return m_action; }

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;
    void paintEvent(QPaintEvent *event) override;
    void showEvent(QShowEvent *event) override;
    void hideEvent(QHideEvent *event) override;

private:
    QLineEdit *m_descEdit;
    QFrame *m_field = nullptr;
    QPointer<QWidget> m_blurTarget;
    Result m_action = Result::Cancelled;
};
