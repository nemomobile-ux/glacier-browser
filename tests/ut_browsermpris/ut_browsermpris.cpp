#include <QDBusObjectPath>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QtTest/QtTest>

// The MPRIS track id must be a D-Bus object path: Amber.Mpris sends it as a QDBusObjectPath, which drops an invalid
// path with the warning "QDBusObjectPath: invalid path".
class Ut_BrowserMpris : public QObject {
    Q_OBJECT

private slots:
    void initTestCase();
    void testTrackIdIsObjectPath_data();
    void testTrackIdIsObjectPath();
    void testTrackIdPerUrl();
    void testNoTrackWithoutPage();

private:
    QString trackId(const QString& url);

    QQmlEngine m_engine;
    QObject* m_mpris = nullptr;
    QObject* m_webView = nullptr;
    QObject* m_metaData = nullptr;
};

void Ut_BrowserMpris::initTestCase()
{
    m_engine.addImportPath(QStringLiteral(STUB_IMPORT_DIR));

    QQmlComponent component(&m_engine, QUrl::fromLocalFile(QStringLiteral(BROWSER_MPRIS_QML)));
    m_mpris = component.create();
    QVERIFY2(m_mpris, qPrintable(component.errorString()));

    // A web view as far as BrowserMpris uses it
    QQmlComponent webView(&m_engine);
    webView.setData("import QtQml\n"
                    "QtObject {\n"
                    "    property url url\n"
                    "    property string title\n"
                    "    property bool recentlyAudible: false\n"
                    "    function runJavaScript(script, callback) {}\n"
                    "}\n",
        QUrl());
    m_webView = webView.create();
    QVERIFY2(m_webView, qPrintable(webView.errorString()));

    const QList<QObject*> children = m_mpris->findChildren<QObject*>();
    for (QObject* child : children) {
        if (child->property("serviceName").toString() == QLatin1String("glacier-browser"))
            m_metaData = child->property("metaData").value<QObject*>();
    }
    QVERIFY(m_metaData);
}

QString Ut_BrowserMpris::trackId(const QString& url)
{
    m_webView->setProperty("url", QUrl(url));
    m_mpris->setProperty("activeWebView", QVariant::fromValue(m_webView));
    return m_metaData->property("trackId").toString();
}

void Ut_BrowserMpris::testTrackIdIsObjectPath_data()
{
    QTest::addColumn<QString>("url");
    QTest::newRow("https") << QStringLiteral("https://nemomobile.net/");
    QTest::newRow("query") << QStringLiteral("https://example.org/a b?q=1&r=%20#top");
    QTest::newRow("file") << QStringLiteral("file:///home/user/Downloads/page.html");
    QTest::newRow("empty") << QString();
}

void Ut_BrowserMpris::testTrackIdIsObjectPath()
{
    QFETCH(QString, url);
    const QString id = trackId(url);
    QVERIFY2(id.startsWith(QLatin1String("/org/glacier/browser/track/")), qPrintable(id));
    QCOMPARE(QDBusObjectPath(id).path(), id);
}

void Ut_BrowserMpris::testTrackIdPerUrl()
{
    const QString first = trackId(QStringLiteral("https://nemomobile.net/"));
    QCOMPARE(trackId(QStringLiteral("https://nemomobile.net/")), first);
    QVERIFY(trackId(QStringLiteral("https://nemomobile.net/news")) != first);
}

void Ut_BrowserMpris::testNoTrackWithoutPage()
{
    m_mpris->setProperty("activeWebView", QVariant::fromValue<QObject*>(nullptr));
    QCOMPARE(m_metaData->property("trackId").toString(), QStringLiteral("/org/mpris/MediaPlayer2/TrackList/NoTrack"));
}

QTEST_GUILESS_MAIN(Ut_BrowserMpris)
#include "ut_browsermpris.moc"
