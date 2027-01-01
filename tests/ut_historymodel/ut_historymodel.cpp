#include <QtTest/QtTest>
#include <QCoreApplication>
#include <QDir>
#include <QSettings>
#include <QSignalSpy>
#include <QSqlQuery>
#include <QTemporaryDir>

#include "dbadapter.h"
#include "historymodel.h"

class Ut_HistoryModel : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void init();
    void testInsertAndReload();
    void testVisitAgain();
    void testSearch();
    void testRemove();
    void testClear();
    void testSearchClear();
};

static QTemporaryDir *s_dataDir = nullptr;

void Ut_HistoryModel::initTestCase()
{
    s_dataDir = new QTemporaryDir();
    QVERIFY(s_dataDir->isValid());
    qputenv("XDG_DATA_HOME", s_dataDir->path().toLocal8Bit());
    QCoreApplication::setOrganizationName(QStringLiteral("NemoMobile"));
    QCoreApplication::setApplicationName(QStringLiteral("glacier-browser-test"));
}

void Ut_HistoryModel::init()
{
    QSqlQuery query(DbAdapter::instance().database());
    query.exec(QStringLiteral("DELETE FROM history"));
}

void Ut_HistoryModel::testInsertAndReload()
{
    HistoryModel model;
    model.insertToHistory(QStringLiteral("https://example.com"), QStringLiteral("Example"));
    model.reload();
    QCOMPARE(model.rowCount(), 1);
    QCOMPARE(model.data(model.index(0), Qt::UserRole).toString(), QStringLiteral("Example"));
    QCOMPARE(model.data(model.index(0), Qt::UserRole + 1).toString(), QStringLiteral("https://example.com"));
    QVERIFY(model.data(model.index(0), Qt::UserRole + 2).toLongLong() > 0);
}

void Ut_HistoryModel::testVisitAgain()
{
    // A page visited again is listed once, with the title and the time of the last visit
    HistoryModel model;
    model.insertToHistory(QStringLiteral("https://example.com"), QStringLiteral("Old title"));
    model.insertToHistory(QStringLiteral("https://nemomobile.net"), QStringLiteral("Nemo"));
    model.insertToHistory(QStringLiteral("https://example.com"), QStringLiteral("Example"));
    model.reload();
    QCOMPARE(model.rowCount(), 2);
    QCOMPARE(model.data(model.index(0), Qt::UserRole + 1).toString(), QStringLiteral("https://example.com"));
    QCOMPARE(model.data(model.index(0), Qt::UserRole).toString(), QStringLiteral("Example"));
    QCOMPARE(model.data(model.index(1), Qt::UserRole + 1).toString(), QStringLiteral("https://nemomobile.net"));
}

void Ut_HistoryModel::testSearch()
{
    HistoryModel model;
    model.insertToHistory(QStringLiteral("https://example.com"), QStringLiteral("Example"));
    model.insertToHistory(QStringLiteral("https://nemomobile.net"), QStringLiteral("Nemo"));
    model.setHistorySearch(QStringLiteral("nemo"));
    QCOMPARE(model.rowCount(), 1);
    QCOMPARE(model.data(model.index(0), Qt::UserRole).toString(), QStringLiteral("Nemo"));
}

void Ut_HistoryModel::testRemove()
{
    HistoryModel model;
    model.insertToHistory(QStringLiteral("https://example.com"), QStringLiteral("Example"));
    model.reload();
    QCOMPARE(model.rowCount(), 1);
    model.removeFromHistory(QStringLiteral("https://example.com"));
    QCOMPARE(model.rowCount(), 0);
}

void Ut_HistoryModel::testClear()
{
    HistoryModel model;
    model.insertToHistory(QStringLiteral("https://a.com"), QStringLiteral("A"));
    model.insertToHistory(QStringLiteral("https://b.com"), QStringLiteral("B"));
    model.reload();
    QCOMPARE(model.rowCount(), 2);
    model.clearHistory();
    QCOMPARE(model.rowCount(), 0);
}

void Ut_HistoryModel::testSearchClear()
{
    HistoryModel model;
    model.insertToHistory(QStringLiteral("https://example.com"), QStringLiteral("Example"));
    model.setHistorySearch(QStringLiteral("exam"));
    QCOMPARE(model.rowCount(), 1);
    model.searchClear();
    QCOMPARE(model.rowCount(), 0);
}

QTEST_MAIN(Ut_HistoryModel)
#include "ut_historymodel.moc"
