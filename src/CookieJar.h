#pragma once

#include <QList>
#include <QNetworkCookie>
#include <QNetworkCookieJar>
#include <QString>

// Shared, persistent cookie jar stored as plain JSON (cookies.json).
// Tabs attach a lightweight proxy jar (createProxy) so QNetworkAccessManager
// owns and destroys its own jar without deleting this shared instance.
class CookieJar : public QNetworkCookieJar
{
    Q_OBJECT

public:
    explicit CookieJar(const QString &filePath = QString(), QObject *parent = nullptr);

    void setPath(const QString &filePath);
    QString path() const { return m_file; }

    bool load();
    bool save() const;

    // Called automatically by QNetworkAccessManager (via proxy).
    QList<QNetworkCookie> cookiesForUrl(const QUrl &url) const override;
    bool setCookiesFromUrl(const QList<QNetworkCookie> &cookieList, const QUrl &url) override;

    // Management API for the Cookies panel and dialog.
    QList<QNetworkCookie> allCookiesList() const;
    int count() const;
    bool upsertCookie(const QNetworkCookie &newCookie,
                      const QString &oldName = QString(),
                      const QString &oldDomain = QString(),
                      const QString &oldPath = QString());
    bool removeCookie(const QString &name, const QString &domain, const QString &path);
    int clearDomain(const QString &domain);
    // Clears all cookies matching a site regardless of a leading dot (e.g. "github.com" clears both ".github.com" and "github.com").
    int clearSite(const QString &site);
    void clearAll();

    // Imports cookies from a Netscape / curl (-c / -b) cookie file.
    // Returns true if the file was opened and parsed successfully.
    bool importNetscapeFile(const QString &filePath, int *importedCount = nullptr);

    // Creates a QNetworkCookieJar owned by `parent` (typically a tab's QNetworkAccessManager)
    // that delegates all reads and writes to this shared CookieJar.
    QNetworkCookieJar *createProxy(QObject *parent = nullptr);

signals:
    void changed();

private:
    static bool sameKey(const QNetworkCookie &c, const QString &name,
                        const QString &domain, const QString &path);
    void purgeExpired();

    QString m_file;
};
