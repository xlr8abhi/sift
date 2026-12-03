#pragma once

#include "Theme.h"

#include <QDialog>
#include <QPointer>

class QButtonGroup;
class QLabel;
class QLineEdit;
class QPushButton;
class QTimer;
class QListWidget;
class ThemePreview;

class ThemePicker : public QDialog
{
    Q_OBJECT

public:
    explicit ThemePicker(QWidget *parent);

    int exec() override;
    void accept() override;
    void reject() override;

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;
    void showEvent(QShowEvent *event) override;
    void hideEvent(QHideEvent *event) override;
    void paintEvent(QPaintEvent *event) override;

private:
    void refill();
    void step(int delta);
    void showTheme(int themeIndex);
    void updateCount();

    QLineEdit *m_search;
    QLabel *m_count;
    QButtonGroup *m_chips = nullptr;
    QListWidget *m_list;
    QPointer<QWidget> m_blurTarget;
    ThemePreview *m_preview = nullptr;
    QPushButton *m_apply = nullptr;
    Theme m_original;
    QTimer *m_previewTimer = nullptr;
    int m_pending = -1;
    int m_filter = 0;
    bool m_committed = false;
};
