#pragma once

#include <QDialog>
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

private:
    void onSaveClicked();
    void browseFile();

    QLineEdit *m_pathEdit;
    QCheckBox *m_unformattedCheck;
    QLabel *m_errorLabel;
    QPushButton *m_saveBtn;
    QString m_defaultFileName;
    QString m_pendingOverwrite;
    QString m_resolvedDir;
    QString m_resolvedPath;
};
