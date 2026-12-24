#ifdef QT_QML_DEBUG
#include <QtQuick>
#endif

#include <QGuiApplication>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQuickWindow>
#include <QtWebEngineQuick>

#include <glacierapp.h>

#include "bookmarksmodel.h"
#include "browseradaptor.h"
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
    BrowserSettings::setUpDefaultProfile();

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

        auto* adaptor = new BrowserAdaptor(window);
        if (auto* engine = GlacierApp::engine()) {
            engine->rootContext()->setContextProperty(QStringLiteral("browserAdaptor"), adaptor);
            if (auto* settings = window->findChild<BrowserSettings*>()) {
                engine->rootContext()->setContextProperty(QStringLiteral("browserSettings"), settings);
            }
        }
        QObject::connect(adaptor, &BrowserAdaptor::urlRequested, window, [window](const QString& url) {
            QMetaObject::invokeMethod(window, "openUrl", Q_ARG(QVariant, url));
        });
        QObject::connect(adaptor, &BrowserAdaptor::activateRequested, window, [window]() {
            window->raise();
            window->requestActivate();
        });
        // A second start with a link (libglacierapp gives its arguments to this one) opens it here
        QObject::connect(GlacierApp::instance(), &GlacierApp::argumentsReceived, window,
            [window](const QStringList& arguments) {
                for (const QString& arg : arguments) {
                    if (!arg.startsWith(QLatin1Char('-')) && !arg.isEmpty()) {
                        QMetaObject::invokeMethod(window, "openUrl", Q_ARG(QVariant, arg));
                    }
                }
            });

        const QStringList args = app->arguments();
        for (int i = 1; i < args.count(); ++i) {
            const QString arg = args.at(i);
            if (!arg.startsWith(QLatin1Char('-')) && !arg.isEmpty()) {
                QMetaObject::invokeMethod(window, "openUrl", Q_ARG(QVariant, arg));
            }
        }
    }

    return app->exec();
}
