#ifdef QT_QML_DEBUG
#include <QtQuick>
#endif

#include <QGuiApplication>
#include <QIcon>
#include <QQmlEngine>
#include <QQuickWebEngineProfile>
#include <QQuickWindow>
#include <QScreen>
#include <QtMath>
#include <QtWebEngineQuick>

#include <glacierapp.h>

#include "bookmarksmodel.h"
#include "historymodel.h"
#include "tabmodel.h"

Q_DECL_EXPORT int main(int argc, char* argv[])
{
    QtWebEngineQuick::initialize();

    QGuiApplication* app = GlacierApp::app(argc, argv);

    bool mobileUserAgent = true;
    if (QScreen* screen = QGuiApplication::primaryScreen()) {
        const QSizeF physicalSize = screen->physicalSize();
        if (physicalSize.width() > 0 && physicalSize.height() > 0) {
            const qreal diagonalInches = qSqrt(qreal(physicalSize.width()) * physicalSize.width()
                                             + qreal(physicalSize.height()) * physicalSize.height())
                / 25.4;
            mobileUserAgent = diagonalInches <= 12.0;
        }
    }

    const QString userAgent = mobileUserAgent
        ? QStringLiteral("Mozilla/5.0 (Linux; Mobile) AppleWebKit/537.36 "
                         "(KHTML, like Gecko) Chrome/120.0.0.0 Mobile Safari/537.36")
        : QStringLiteral("Mozilla/5.0 (X11; Linux x86_64) AppleWebKit/537.36 "
                         "(KHTML, like Gecko) Chrome/120.0.0.0 Safari/537.36");
    QQuickWebEngineProfile::defaultProfile()->setHttpUserAgent(userAgent);
    app->setOrganizationName(QStringLiteral("NemoMobile"));

    qmlRegisterType<BookmarksModel>("org.glacier.browser", 1, 0, "BookmarksModel");
    qmlRegisterType<HistoryModel>("org.glacier.browser", 1, 0, "HistoryModel");
    qmlRegisterType<TabModel>("org.glacier.browser", 1, 0, "TabModel");

    QQuickWindow* window = GlacierApp::showWindow();
    if (window) {
        window->setTitle(QObject::tr("Browser"));
        window->setIcon(QIcon(QStringLiteral("/usr/share/glacier-browser/icons/glacier-browser.png")));
    }

    return app->exec();
}
