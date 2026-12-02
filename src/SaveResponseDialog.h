#pragma once

#include <QDialog>
#include <QPointer>
#include <QString>

class QCheckBox;
class QLabel;
class QLineEdit;
class QPushButton;

class SaveResponseDialog : public QDialog
{
    Q_OBJECT

public:
    explicit SaveResponseDialog(const QString &defaultDir, const QString &defaultFileName,
                                bool defaultUnformatted, QWidget *parent = nullptr);

    QString directory() const { return m_resolvedDir; }
    QString filePath() const { return m_resolvedPath; }
    bool unformatted() const;
    int exec() override;

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;
    void paintEvent(QPaintEvent *event) override;
    void showEvent(QShowEvent *event) override;
    void hideEvent(QHideEvent *event) override;

private:
    void onSaveClicked();
    void browseFile();

    QLineEdit *m_pathEdit;
    QCheckBox *m_unformattedCheck;
    QLabel *m_errorLabel;
    QPushButton *m_saveBtn;
    QPointer<QWidget> m_blurTarget;
    QString m_defaultFileName;
    QString m_formattedDefaultPath;
    QString m_rawDefaultPath;
    QString m_lastFileName;
    bool m_justPasted = false;
    bool m_pathEditedByUser = false;
    QString m_pendingOverwrite;
    QString m_resolvedDir;
    QString m_resolvedPath;
};
