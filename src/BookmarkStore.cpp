#include "BookmarkStore.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QUuid>

BookmarkStore::BookmarkStore(const QString &filePath)
    : m_file(filePath)
{
}

QList<Bookmark> BookmarkStore::loadAll() const
{
    if (m_loaded)
        return m_cache;

    m_cache.clear();
    m_loaded = true;

    if (m_file.isEmpty())
        return m_cache;

    QFile file(m_file);
    if (!file.open(QIODevice::ReadOnly))
        return m_cache;

    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    if (!doc.isArray())
        return m_cache;

    const QJsonArray arr = doc.array();
    for (const QJsonValue &val : arr) {
        if (!val.isObject())
            continue;
        const QJsonObject obj = val.toObject();
        Bookmark bm;
        bm.id = obj.value("id").toString();
        bm.description = obj.value("description").toString();
        bm.request = obj.value("request").toObject();
        bm.time = QDateTime::fromString(obj.value("time").toString(), Qt::ISODate);
        if (!bm.time.isValid())
            bm.time = QDateTime::currentDateTime();
        m_cache.append(bm);
    }
    return m_cache;
}

bool BookmarkStore::save(Bookmark &bookmark)
{
    loadAll();
    if (bookmark.id.isEmpty())
        bookmark.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    if (!bookmark.time.isValid())
        bookmark.time = QDateTime::currentDateTime();

    int existingIdx = -1;
    for (int i = 0; i < m_cache.size(); ++i) {
        if (m_cache.at(i).id == bookmark.id) {
            existingIdx = i;
            break;
        }
    }

    if (existingIdx >= 0)
        m_cache[existingIdx] = bookmark;
    else
        m_cache.prepend(bookmark);

    return writeAll(m_cache);
}

bool BookmarkStore::remove(const QString &id)
{
    loadAll();
    for (int i = 0; i < m_cache.size(); ++i) {
        if (m_cache.at(i).id == id) {
            m_cache.removeAt(i);
            return writeAll(m_cache);
        }
    }
    return false;
}

bool BookmarkStore::isBookmarked(const QString &method, const QString &url) const
{
    return findByRequest(method, url).has_value();
}

std::optional<Bookmark> BookmarkStore::findByRequest(const QString &method, const QString &url) const
{
    loadAll();
    const QString trimmedUrl = url.trimmed();
    for (const Bookmark &bm : m_cache) {
        if (bm.request.value("method").toString().compare(method, Qt::CaseInsensitive) == 0
            && bm.request.value("url").toString().trimmed() == trimmedUrl) {
            return bm;
        }
    }
    return std::nullopt;
}

std::optional<Bookmark> BookmarkStore::findById(const QString &id) const
{
    loadAll();
    for (const Bookmark &bm : m_cache) {
        if (bm.id == id)
            return bm;
    }
    return std::nullopt;
}

bool BookmarkStore::writeAll(const QList<Bookmark> &list) const
{
    if (m_file.isEmpty())
        return false;

    QFileInfo fi(m_file);
    QDir().mkpath(fi.absolutePath());

    QJsonArray arr;
    for (const Bookmark &bm : list) {
        QJsonObject obj;
        obj["id"] = bm.id;
        obj["description"] = bm.description;
        obj["time"] = bm.time.toString(Qt::ISODate);
        obj["request"] = bm.request;
        arr.append(obj);
    }

    QFile file(m_file);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate))
        return false;

    file.write(QJsonDocument(arr).toJson(QJsonDocument::Indented));
    return true;
}
