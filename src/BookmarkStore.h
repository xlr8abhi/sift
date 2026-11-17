#pragma once

#include <QDateTime>
#include <QJsonObject>
#include <QList>
#include <QString>
#include <optional>

struct Bookmark
{
    QString id;
    QString description; // user-entered description up to 30 chars
    QJsonObject request;
    QDateTime time;
};

class BookmarkStore
{
public:
    explicit BookmarkStore(const QString &filePath = QString());

    void setPath(const QString &filePath) { m_file = filePath; }
    QString path() const { return m_file; }

    QList<Bookmark> loadAll() const;
    bool save(Bookmark &bookmark);
    bool remove(const QString &id);
    bool isBookmarked(const QString &method, const QString &url) const;
    std::optional<Bookmark> findByRequest(const QString &method, const QString &url) const;
    std::optional<Bookmark> findById(const QString &id) const;

private:
    bool writeAll(const QList<Bookmark> &list) const;

    QString m_file;
    mutable QList<Bookmark> m_cache;
    mutable bool m_loaded = false;
};
