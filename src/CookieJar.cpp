#include "CookieJar.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QPointer>
#include <QSaveFile>
#include <QTimeZone>
#include <QUrl>

namespace {

// Lightweight forwarding jar so QNetworkAccessManager can take ownership
// and destroy it with its tab without destroying the shared CookieJar.
class ProxyCookieJar : public QNetworkCookieJar
{
public:
    ProxyCookieJar(CookieJar *target, QObject *parent)
        : QNetworkCookieJar(parent)
        , m_target(target)
    {
    }

    QList<QNetworkCookie> cookiesForUrl(const QUrl &url) const override
    {
        return m_target ? m_target->cookiesForUrl(url) : QList<QNetworkCookie>{};
    }

    bool setCookiesFromUrl(const QList<QNetworkCookie> &cookieList, const QUrl &url) override
    {
        return m_target ? m_target->setCookiesFromUrl(cookieList, url) : false;
    }

private:
    QPointer<CookieJar> m_target;
};

QString normalizeDomain(const QString &domain)
{
    return domain.trimmed().toLower();
}

QString normalizePath(const QString &path)
{
    const QString trimmed = path.trimmed();
    return trimmed.isEmpty() ? QStringLiteral("/") : trimmed;
}

} // namespace

CookieJar::CookieJar(const QString &filePath, QObject *parent)
    : QNetworkCookieJar(parent)
    , m_file(filePath)
{
}

void CookieJar::setPath(const QString &filePath)
{
    m_file = filePath;
}

bool CookieJar::sameKey(const QNetworkCookie &c, const QString &name,
                        const QString &domain, const QString &path)
{
    return QString::fromUtf8(c.name()) == name
           && normalizeDomain(c.domain()) == normalizeDomain(domain)
           && normalizePath(c.path()) == normalizePath(path);
}

void CookieJar::purgeExpired()
{
    const QDateTime now = QDateTime::currentDateTimeUtc();
    QList<QNetworkCookie> current = allCookies();
    bool removed = false;
    for (int i = current.size() - 1; i >= 0; --i) {
        const QDateTime exp = current.at(i).expirationDate();
        if (exp.isValid() && exp <= now) {
            current.removeAt(i);
            removed = true;
        }
    }
    if (removed)
        setAllCookies(current);
}

bool CookieJar::load()
{
    if (m_file.isEmpty())
        return false;

    QFile file(m_file);
    if (!file.open(QIODevice::ReadOnly))
        return false;

    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    if (!doc.isArray())
        return false;

    const QDateTime now = QDateTime::currentDateTimeUtc();
    QList<QNetworkCookie> loaded;
    for (const QJsonValue &val : doc.array()) {
        if (!val.isObject())
            continue;
        const QJsonObject obj = val.toObject();
        const QByteArray name = obj.value("name").toString().toUtf8();
        if (name.isEmpty())
            continue;

        QNetworkCookie cookie(name, obj.value("value").toString().toUtf8());
        cookie.setDomain(normalizeDomain(obj.value("domain").toString()));
        cookie.setPath(normalizePath(obj.value("path").toString()));
        cookie.setHttpOnly(obj.value("httpOnly").toBool(false));
        cookie.setSecure(obj.value("secure").toBool(false));

        const QString expStr = obj.value("expires").toString();
        if (!expStr.isEmpty()) {
            const QDateTime exp = QDateTime::fromString(expStr, Qt::ISODate);
            if (exp.isValid()) {
                if (exp.toUTC() <= now)
                    continue; // skip already expired
                cookie.setExpirationDate(exp.toUTC());
            }
        }
        loaded.append(cookie);
    }

    setAllCookies(loaded);
    emit changed();
    return true;
}

bool CookieJar::save() const
{
    if (m_file.isEmpty())
        return false;

    const QFileInfo fi(m_file);
    QDir().mkpath(fi.absolutePath());

    const QDateTime now = QDateTime::currentDateTimeUtc();
    QJsonArray arr;
    for (const QNetworkCookie &cookie : allCookies()) {
        const QDateTime exp = cookie.expirationDate();
        if (exp.isValid() && exp.toUTC() <= now)
            continue;

        QJsonObject obj;
        obj["name"] = QString::fromUtf8(cookie.name());
        obj["value"] = QString::fromUtf8(cookie.value());
        obj["domain"] = normalizeDomain(cookie.domain());
        obj["path"] = normalizePath(cookie.path());
        if (exp.isValid())
            obj["expires"] = exp.toUTC().toString(Qt::ISODate);
        if (cookie.isHttpOnly())
            obj["httpOnly"] = true;
        if (cookie.isSecure())
            obj["secure"] = true;
        arr.append(obj);
    }

    QSaveFile file(m_file);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate))
        return false;

    file.write(QJsonDocument(arr).toJson(QJsonDocument::Indented));
    return file.commit();
}

QList<QNetworkCookie> CookieJar::cookiesForUrl(const QUrl &url) const
{
    return QNetworkCookieJar::cookiesForUrl(url);
}

bool CookieJar::setCookiesFromUrl(const QList<QNetworkCookie> &cookieList, const QUrl &url)
{
    if (cookieList.isEmpty())
        return false;

    const bool updated = QNetworkCookieJar::setCookiesFromUrl(cookieList, url);
    if (updated) {
        purgeExpired();
        save();
        emit changed();
    }
    return updated;
}

QList<QNetworkCookie> CookieJar::allCookiesList() const
{
    return allCookies();
}

int CookieJar::count() const
{
    return allCookies().size();
}

bool CookieJar::upsertCookie(const QNetworkCookie &newCookie,
                             const QString &oldName,
                             const QString &oldDomain,
                             const QString &oldPath)
{
    if (newCookie.name().trimmed().isEmpty())
        return false;

    QNetworkCookie cookie = newCookie;
    cookie.setName(cookie.name().trimmed());
    cookie.setDomain(normalizeDomain(cookie.domain()));
    cookie.setPath(normalizePath(cookie.path()));

    QList<QNetworkCookie> list = allCookies();

    // If editing an existing cookie (especially if name/domain/path changed), remove the old key first.
    if (!oldName.isEmpty()) {
        for (int i = list.size() - 1; i >= 0; --i) {
            if (sameKey(list.at(i), oldName, oldDomain, oldPath))
                list.removeAt(i);
        }
    }

    // Also replace any cookie with the exact same new key.
    const QString newName = QString::fromUtf8(cookie.name());
    for (int i = list.size() - 1; i >= 0; --i) {
        if (sameKey(list.at(i), newName, cookie.domain(), cookie.path()))
            list.removeAt(i);
    }

    list.append(cookie);
    setAllCookies(list);
    save();
    emit changed();
    return true;
}

bool CookieJar::removeCookie(const QString &name, const QString &domain, const QString &path)
{
    QList<QNetworkCookie> list = allCookies();
    bool removed = false;
    for (int i = list.size() - 1; i >= 0; --i) {
        if (sameKey(list.at(i), name, domain, path)) {
            list.removeAt(i);
            removed = true;
        }
    }
    if (removed) {
        setAllCookies(list);
        save();
        emit changed();
    }
    return removed;
}

int CookieJar::clearDomain(const QString &domain)
{
    const QString target = normalizeDomain(domain);
    QList<QNetworkCookie> list = allCookies();
    int removed = 0;
    for (int i = list.size() - 1; i >= 0; --i) {
        if (normalizeDomain(list.at(i).domain()) == target) {
            list.removeAt(i);
            ++removed;
        }
    }
    if (removed > 0) {
        setAllCookies(list);
        save();
        emit changed();
    }
    return removed;
}

int CookieJar::clearSite(const QString &site)
{
    QString target = normalizeDomain(site);
    while (target.startsWith('.'))
        target.remove(0, 1);
    if (target.isEmpty())
        return 0;

    QList<QNetworkCookie> list = allCookies();
    int removed = 0;
    for (int i = list.size() - 1; i >= 0; --i) {
        QString dom = normalizeDomain(list.at(i).domain());
        while (dom.startsWith('.'))
            dom.remove(0, 1);
        if (dom == target) {
            list.removeAt(i);
            ++removed;
        }
    }
    if (removed > 0) {
        setAllCookies(list);
        save();
        emit changed();
    }
    return removed;
}

void CookieJar::clearAll()
{
    if (allCookies().isEmpty())
        return;
    setAllCookies({});
    save();
    emit changed();
}

bool CookieJar::importNetscapeFile(const QString &filePath, int *importedCount)
{
    if (importedCount)
        *importedCount = 0;

    QString path = filePath.trimmed();
    if (path.startsWith(QStringLiteral("~/")))
        path = QDir::homePath() + path.mid(1);

    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return false;

    const QDateTime now = QDateTime::currentDateTimeUtc();
    QList<QNetworkCookie> list = allCookies();
    int added = 0;

    const QByteArray raw = file.readAll();
    const QList<QByteArray> lines = raw.split('\n');
    for (QByteArray line : lines) {
        if (line.endsWith('\r'))
            line.chop(1);
        if (line.isEmpty())
            continue;

        bool httpOnly = false;
        if (line.startsWith("#HttpOnly_")) {
            httpOnly = true;
            line = line.mid(10);
        } else if (line.startsWith('#')) {
            continue;
        }

        const QList<QByteArray> parts = line.split('\t');
        if (parts.size() < 7)
            continue;

        const QString domain = normalizeDomain(QString::fromUtf8(parts.at(0)));
        const QString cPath = normalizePath(QString::fromUtf8(parts.at(2)));
        const bool secure = parts.at(3).trimmed().compare("TRUE", Qt::CaseInsensitive) == 0;
        bool expOk = false;
        const qint64 expSecs = parts.at(4).trimmed().toLongLong(&expOk);
        const QString name = QString::fromUtf8(parts.at(5)).trimmed();
        QByteArray value = parts.at(6);
        for (int i = 7; i < parts.size(); ++i) {
            value.append('\t');
            value.append(parts.at(i));
        }

        if (domain.isEmpty() || name.isEmpty())
            continue;

        QNetworkCookie cookie(name.toUtf8(), value);
        cookie.setDomain(domain);
        cookie.setPath(cPath);
        cookie.setHttpOnly(httpOnly);
        cookie.setSecure(secure);

        if (expOk && expSecs > 0) {
            const QDateTime exp = QDateTime::fromSecsSinceEpoch(expSecs, QTimeZone::UTC);
            if (exp <= now)
                continue;
            cookie.setExpirationDate(exp);
        }

        for (int i = list.size() - 1; i >= 0; --i) {
            if (sameKey(list.at(i), name, domain, cPath))
                list.removeAt(i);
        }
        list.append(cookie);
        ++added;
    }

    if (added > 0) {
        setAllCookies(list);
        save();
        emit changed();
    }
    if (importedCount)
        *importedCount = added;
    return true;
}

QNetworkCookieJar *CookieJar::createProxy(QObject *parent)
{
    return new ProxyCookieJar(this, parent);
}
