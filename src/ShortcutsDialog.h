#pragma once

#include <QDialog>
#include <QList>

class QLineEdit;
class QWidget;

class ShortcutsDialog : public QDialog
{
    Q_OBJECT

public:
    explicit ShortcutsDialog(QWidget *parent = nullptr);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;
    void paintEvent(QPaintEvent *event) override;

private:
    struct RowItem
    {
        QWidget *row = nullptr;
        QString searchText;
    };
    struct GroupItem
    {
        QWidget *box = nullptr;
        QList<RowItem> rows;
    };

    void applyFilter(const QString &query);

    QLineEdit *m_search = nullptr;
    QList<GroupItem> m_groups;
};
