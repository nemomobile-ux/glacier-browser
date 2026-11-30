#ifdef QT_QML_DEBUG
#include <QtQuick>
#endif

#include <QGuiApplication>
#include <QIcon>
#include <QQmlEngine>
#include <QQuickWindow>
#include <QtWebEngineQuick>

#include <glacierapp.h>

#include "bookmarksmodel.h"
#include "browsersettings.h"
#include "downloadmodel.h"
#include "historymodel.h"
#include "searchenginemodel.h"
#include "tabmodel.h"

Q_DECL_EXPORT int main(int argc, char* argv[])
{
    QtWebEngineQuick::initialize();

    QGuiApplication* app = GlacierApp::app(argc, argv);
    app->setOrganizationName(QStringLiteral("NemoMobile"));

    qmlRegisterType<BookmarksModel>("org.glacier.browser", 1, 0, "BookmarksModel");
    qmlRegisterType<BrowserSettings>("org.glacier.browser", 1, 0, "BrowserSettings");
    qmlRegisterType<DownloadModel>("org.glacier.browser", 1, 0, "DownloadModel");
    qmlRegisterType<HistoryModel>("org.glacier.browser", 1, 0, "HistoryModel");
    qmlRegisterType<SearchEngineModel>("org.glacier.browser", 1, 0, "SearchEngineModel");
    qmlRegisterType<TabModel>("org.glacier.browser", 1, 0, "TabModel");

    QQuickWindow* window = GlacierApp::showWindow();
    if (window) {
        window->setTitle(QObject::tr("Browser"));
        window->setIcon(QIcon(QStringLiteral("/usr/share/glacier-browser/icons/glacier-browser.png")));
    }

    return app->exec();
}
