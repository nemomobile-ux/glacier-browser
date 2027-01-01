#include <QtTest/QtTest>
#include <QSettings>
#include <QSignalSpy>
#include <QTemporaryDir>

#include "searchenginemodel.h"

class Ut_SearchEngineModel : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void cleanup();
    void testDefaultEngines();
    void testAddRemove();
    void testDefaultIndex();
    void testSearchUrl();
    void testDefaultHomeUrl();
    void testAddFromOpenSearchXml();
    void testPersistence();
    void testResolveInputKeyword();
};

static QTemporaryDir *s_configDir = nullptr;

void Ut_SearchEngineModel::initTestCase()
{
    s_configDir = new QTemporaryDir();
    QVERIFY(s_configDir->isValid());
    QCoreApplication::setOrganizationName(QStringLiteral("NemoMobile"));
    QCoreApplication::setApplicationName(QStringLiteral("glacier-browser-test"));
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, s_configDir->path());
}

void Ut_SearchEngineModel::cleanup()
{
    QSettings settings;
    settings.clear();
    settings.sync();
}

void Ut_SearchEngineModel::testDefaultEngines()
{
    SearchEngineModel model;
    QCOMPARE(model.rowCount(), 4);
    QCOMPARE(model.defaultIndex(), 0);
    QCOMPARE(model.data(model.index(0), Qt::UserRole).toString(), QStringLiteral("DuckDuckGo"));
}

void Ut_SearchEngineModel::testAddRemove()
{
    SearchEngineModel model;
    const int initial = model.rowCount();
    model.addEngine(QStringLiteral("Test"), QStringLiteral("https://test.example/?q=%s"), QStringLiteral("t"));
    QCOMPARE(model.rowCount(), initial + 1);
    model.addEngine(QStringLiteral("Bad"), QStringLiteral("https://no-placeholder.example/"));
    QCOMPARE(model.rowCount(), initial + 1);

    model.removeEngine(initial);
    QCOMPARE(model.rowCount(), initial);
    model.removeEngine(0); // cannot remove last? but we have 4, so ok
    QVERIFY(model.rowCount() >= 1);
}

void Ut_SearchEngineModel::testDefaultIndex()
{
    SearchEngineModel model;
    QSignalSpy spy(&model, &SearchEngineModel::defaultIndexChanged);
    model.setDefaultIndex(1);
    QCOMPARE(model.defaultIndex(), 1);
    QCOMPARE(spy.count(), 1);
    model.setDefaultIndex(1);
    QCOMPARE(spy.count(), 1);
}

void Ut_SearchEngineModel::testSearchUrl()
{
    SearchEngineModel model;
    const QString url = model.searchUrl(QStringLiteral("hello world"));
    QVERIFY(url.contains(QStringLiteral("hello%20world")));
    QVERIFY(url.contains(QStringLiteral("duckduckgo.com")));
}

void Ut_SearchEngineModel::testDefaultHomeUrl()
{
    SearchEngineModel model;
    QCOMPARE(model.defaultHomeUrl(), QStringLiteral("https://duckduckgo.com"));

    // An engine on another port keeps its port
    model.addEngine(QStringLiteral("Local"), QStringLiteral("http://localhost:8080/search?q=%s"));
    model.setDefaultIndex(model.rowCount() - 1);
    QCOMPARE(model.defaultHomeUrl(), QStringLiteral("http://localhost:8080"));
}

void Ut_SearchEngineModel::testAddFromOpenSearchXml()
{
    SearchEngineModel model;
    const int initial = model.rowCount();
    const QString xml = QStringLiteral(
        "<OpenSearchDescription>"
        "  <ShortName>Example</ShortName>"
        "  <Url type=\"text/html\" template=\"https://example.com/search?q={searchTerms}\"/>"
        "</OpenSearchDescription>");
    QVERIFY(model.addEngineFromOpenSearch(xml));
    QCOMPARE(model.rowCount(), initial + 1);
    QCOMPARE(model.data(model.index(initial), Qt::UserRole).toString(), QStringLiteral("Example"));
}

void Ut_SearchEngineModel::testPersistence()
{
    {
        SearchEngineModel model;
        model.addEngine(QStringLiteral("Persisted"), QStringLiteral("https://p.example/?q=%s"));
        model.setDefaultIndex(model.rowCount() - 1);
    }
    {
        SearchEngineModel model;
        QCOMPARE(model.data(model.index(model.rowCount() - 1), Qt::UserRole).toString(), QStringLiteral("Persisted"));
        QCOMPARE(model.defaultIndex(), model.rowCount() - 1);
    }
}

void Ut_SearchEngineModel::testResolveInputKeyword()
{
    SearchEngineModel model;
    const QString url = model.resolveInput(QStringLiteral("g hello world"));
    QVERIFY(url.contains(QStringLiteral("google.com")));
    QVERIFY(url.contains(QStringLiteral("hello%20world")));
}

QTEST_MAIN(Ut_SearchEngineModel)
#include "ut_searchenginemodel.moc"
