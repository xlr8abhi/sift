#pragma once

#include "BuiltRequest.h"

#include <QList>
#include <QString>
#include <QWidget>

class QScrollArea;
class QTableWidget;
class QVBoxLayout;

// Simple editor for multipart/form-data body rows (text fields and file uploads).
class MultipartTable : public QWidget
{
    Q_OBJECT

public:
    struct Row
    {
        QString key;
        QString value; // text value or local file path when isFile == true
        bool isFile = false;
        bool enabled = true;
    };

    explicit MultipartTable(QWidget *parent = nullptr);

    // Match row height and checkbox column width to a sibling KeyValueTable (e.g. Form).
    void matchTable(QTableWidget *table);
    void syncMetrics();
    void setMetrics(int rowHeight, int checkWidth);

    QList<MultipartPart> parts(bool enabledOnly = true) const;
    QList<Row> rows() const;
    void setRows(const QList<Row> &rows);
    int activeCount() const;
    bool isEmpty() const;

signals:
    void changed();

protected:
    void showEvent(QShowEvent *event) override;

private:
    void addRowWidget(const Row &row, bool trailing);
    void normalize();
    void clearRows();

    QTableWidget *m_refTable = nullptr;
    QWidget *m_rowsContainer = nullptr;
    QVBoxLayout *m_rowsLayout = nullptr;
    QScrollArea *m_scroll = nullptr;
    QList<QWidget *> m_rowWidgets;
    int m_rowHeight = 34;
    int m_checkWidth = 32;
    bool m_busy = false;
};
