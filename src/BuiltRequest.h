#pragma once

#include <QByteArray>
#include <QList>
#include <QPair>
#include <QString>
#include <QUrl>

struct MultipartPart
{
    QString key;
    QString value; // text value, or file path when isFile is true
    bool isFile = false;
};

struct BuiltRequest
{
    QString method;
    QUrl url;
    QList<QPair<QString, QString>> headers;
    QByteArray body;
    QList<MultipartPart> multipart;
};
