#pragma once

#include "HistoryStore.h"
#include "BookmarkStore.h"
#include "CookieJar.h"

#include <QElapsedTimer>
#include <QJsonObject>
#include <QList>
#include <QMainWindow>
#include <QSet>
#include <functional>

class QLabel;
class PathBar;
class QLineEdit;
class QStackedWidget;
class QTabWidget;
class QToolButton;
class HistoryTree;
class BookmarkTree;
class CookieTree;
class Switch;
class ThemeRow;
class QButtonGroup;
class RequestTab;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;
    void closeEvent(QCloseEvent *event) override;

private:
    RequestTab *currentTab() const;
    RequestTab *addTab();
    void newTab();
    void closeTab(int index);
    void stepTab(int delta);
    void updateTabTitle(RequestTab *tab);
    void updateTabOverflow();
    void applyToTabs(const std::function<void(RequestTab *)> &fn);

    QString sessionPath() const;
    void saveSession() const;
    bool restoreSession();

    void buildMenus();
    void openHistoryFolder();
    void openBookmarkFolder();
    void openCookieFolder();
    void clearHistory();
    void clearCookies();
    void showShortcuts();
    void openThemePicker();
    void onThemeChanged();

    void recordHistory(const QJsonObject &request, int status, const QString &reason, qint64 ms, qint64 size);
    void openHistoryEntry(int index);
    void rebuildHistory();
    void recolorHistory();
    void applyHistoryFilter();
    void toggleSidebar();
    void toggleHistory();
    void toggleBookmarks();
    void toggleCookies();
    void toggleSettings();
    void focusFilter();

    void bookmarkTab(int index);
    void bookmarkHistoryEntry(int index);
    void openBookmark(const QString &id);
    void editBookmark(const QString &id);
    void removeBookmark(const QString &id);
    void rebuildBookmarks();
    void applyBookmarkFilter();
    void updateAllTabBookmarks();

    void addCookie();
    void editCookie(const QString &name, const QString &domain, const QString &path);
    void removeCookie(const QString &name, const QString &domain, const QString &path);
    void clearCookieSite(const QString &site);
    QString currentTabSite() const;
    void rebuildCookies();
    void applyCookieFilter();

    QTabWidget *m_tabs;
    QToolButton *m_tabList = nullptr;
    bool m_wrap = false;
    bool m_sideBySide = false;

    HistoryStore m_store;
    BookmarkStore m_bookmarkStore;
    CookieJar m_cookieJar;
    QList<HistoryEntry> m_entries;
    QWidget *m_sideContainer;
    QWidget *m_sidebar;
    QWidget *m_bookmarkPanel = nullptr;
    QWidget *m_cookiePanel = nullptr;
    QStackedWidget *m_panels;
    QToolButton *m_historyButton;
    QToolButton *m_bookmarksButton = nullptr;
    QToolButton *m_cookiesButton = nullptr;
    QToolButton *m_settingsButton = nullptr;
    QLineEdit *m_filter;
    QLabel *m_historyTitle;
    HistoryTree *m_historyTree;
    QLineEdit *m_bookmarkFilter = nullptr;
    QLabel *m_bookmarkTitle = nullptr;
    BookmarkTree *m_bookmarkTree = nullptr;
    QLineEdit *m_cookieFilter = nullptr;
    QLabel *m_cookieTitle = nullptr;
    CookieTree *m_cookieTree = nullptr;
    QButtonGroup *m_cookieChips = nullptr;
    QSet<QString> m_collapsedCookieSites;
    QButtonGroup *m_chips;
    Switch *m_sideSwitch = nullptr;
    Switch *m_wrapSwitch = nullptr;
    ThemeRow *m_themeRow = nullptr;
    QLabel *m_dataCount = nullptr;
    QLabel *m_bookmarkDataCount = nullptr;
    QLabel *m_cookieDataCount = nullptr;
    QLabel *m_selectionInfo = nullptr;
    PathBar *m_pathBar = nullptr;

    bool m_ctrlTapClean = false;
    bool m_altTapClean = false;
    QElapsedTimer m_ctrlTapTimer;
    QElapsedTimer m_altTapTimer;
};
