#include <QCoreApplication>
#include <QObject>
#include <QQmlContext>
#include <QQmlEngine>
#include <QtQuickTest>
#include <QtWebEngineQuick>

#include "browsersettings.h"

// WebContentView adds every page that a normal tab loads to the history of the application.
class HistoryStub : public QObject {
    Q_OBJECT
public:
    using QObject::QObject;
    Q_INVOKABLE void insertToHistory(const QString& url, const QString& title)
    {
        Q_UNUSED(url)
        Q_UNUSED(title)
    }
};

class Setup : public QObject {
    Q_OBJECT
public:
    Setup()
    {
        // Must run before QGuiApplication exists.
        QtWebEngineQuick::initialize();
    }

public slots:
    void applicationAvailable()
    {
        // The same order as in main.cpp: the profile is set up before any view uses it.
        QCoreApplication::setOrganizationName(QStringLiteral("NemoMobile"));
        QCoreApplication::setApplicationName(QStringLiteral("glacier-browser-test"));
        BrowserSettings::setUpDefaultProfile();
    }

    void qmlEngineAvailable(QQmlEngine* engine)
    {
        engine->rootContext()->setContextProperty(QStringLiteral("historyModel"), new HistoryStub(engine));
    }
};

QUICK_TEST_MAIN_WITH_SETUP(webprofile, Setup)

#include "tst_webprofile.moc"
