#pragma once

#include <QDialog>
#include <QString>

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

    QString description() const;
    Result actionResult() const { return m_action; }

private:
    QLineEdit *m_descEdit;
    Result m_action = Result::Cancelled;
};
