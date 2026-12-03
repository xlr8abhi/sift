#pragma once

#include <QDialog>
#include <QList>
#include <QPointer>

class QLineEdit;
class QWidget;

class ShortcutsDialog : public QDialog
{
    Q_OBJECT

public:
    explicit ShortcutsDialog(QWidget *parent = nullptr);
    int exec() override;

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;
    void showEvent(QShowEvent *event) override;
    void hideEvent(QHideEvent *event) override;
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
    QPointer<QWidget> m_blurTarget;
};
