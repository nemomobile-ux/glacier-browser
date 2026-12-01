#include <QClipboard>
#include <QGuiApplication>
#include <QSettings>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest/QtTest>
#include <QtWebEngineQuick>

#include "browsersettings.h"
#include "downloadmodel.h"

class Ut_BrowserSettings : public QObject {
    Q_OBJECT

private slots:
    void initTestCase();
    void cleanup();
    void testDefaultUserAgentMode();
    void testSetUserAgentMode();
    void testInvalidUserAgentMode();
    void testDownloadModelProperty();
    void testSitePermissions();
    void testCopyToClipboard();
};

static QTemporaryDir* s_configDir = nullptr;

void Ut_BrowserSettings::initTestCase()
{
    s_configDir = new QTemporaryDir();
    QVERIFY(s_configDir->isValid());
    QCoreApplication::setOrganizationName(QStringLiteral("NemoMobile"));
    QCoreApplication::setApplicationName(QStringLiteral("glacier-browser-test"));
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, s_configDir->path());
}

void Ut_BrowserSettings::cleanup()
{
    QSettings settings;
    settings.clear();
    settings.sync();
}

void Ut_BrowserSettings::testDefaultUserAgentMode()
{
    BrowserSettings settings;
    QCOMPARE(settings.userAgentMode(), QStringLiteral("auto"));
}

void Ut_BrowserSettings::testSetUserAgentMode()
{
    BrowserSettings settings;
    QSignalSpy spy(&settings, &BrowserSettings::userAgentModeChanged);
    settings.setUserAgentMode(QStringLiteral("desktop"));
    QCOMPARE(settings.userAgentMode(), QStringLiteral("desktop"));
    QCOMPARE(spy.count(), 1);
    settings.setUserAgentMode(QStringLiteral("desktop"));
    QCOMPARE(spy.count(), 1);
}

void Ut_BrowserSettings::testInvalidUserAgentMode()
{
    BrowserSettings settings;
    settings.setUserAgentMode(QStringLiteral("bogus"));
    QCOMPARE(settings.userAgentMode(), QStringLiteral("auto"));
}

void Ut_BrowserSettings::testDownloadModelProperty()
{
    BrowserSettings settings;
    QCOMPARE(settings.downloadModel(), nullptr);
    DownloadModel model;
    QSignalSpy spy(&settings, &BrowserSettings::downloadModelChanged);
    settings.setDownloadModel(&model);
    QCOMPARE(settings.downloadModel(), &model);
    QCOMPARE(spy.count(), 1);
}

void Ut_BrowserSettings::testSitePermissions()
{
    BrowserSettings settings;
    QCOMPARE(settings.sitePermission(QStringLiteral("https://example.com"), 1), -1);
    settings.setSitePermission(QStringLiteral("https://example.com"), 1, true);
    QCOMPARE(settings.sitePermission(QStringLiteral("https://example.com"), 1), 1);
    settings.setSitePermission(QStringLiteral("https://example.com"), 1, false);
    QCOMPARE(settings.sitePermission(QStringLiteral("https://example.com"), 1), 0);
}

void Ut_BrowserSettings::testCopyToClipboard()
{
    BrowserSettings settings;
    const QString text = QStringLiteral("https://example.com/share");
    settings.copyToClipboard(text);
    QClipboard* clipboard = QGuiApplication::clipboard();
    QVERIFY(clipboard);
    QCOMPARE(clipboard->text(), text);
}

int main(int argc, char** argv)
{
    QtWebEngineQuick::initialize();
    QGuiApplication app(argc, argv);
    Ut_BrowserSettings tc;
    return QTest::qExec(&tc, argc, argv);
}
#include "ut_browsersettings.moc"
