#include <QtTest/QtTest>
#include <QSignalSpy>
#include <QSqlQuery>
#include <QTemporaryDir>

#include "bookmarksmodel.h"
#include "dbadapter.h"

class Ut_BookmarksModel : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void init();
    void testInsertAndLoad();
    void testInsertEmptyIgnored();
    void testRemove();
    void testDataRoles();
    void testUpdateBookmark();
};

static QTemporaryDir *s_dataDir = nullptr;

void Ut_BookmarksModel::initTestCase()
{
    s_dataDir = new QTemporaryDir();
    QVERIFY(s_dataDir->isValid());
    qputenv("XDG_DATA_HOME", s_dataDir->path().toLocal8Bit());
    QCoreApplication::setOrganizationName(QStringLiteral("NemoMobile"));
    QCoreApplication::setApplicationName(QStringLiteral("glacier-browser-test"));
}

void Ut_BookmarksModel::init()
{
    QSqlQuery query(DbAdapter::instance().database());
    query.exec(QStringLiteral("DELETE FROM bookmarks"));
}

void Ut_BookmarksModel::testInsertAndLoad()
{
    BookmarksModel model;
    QCOMPARE(model.rowCount(), 0);
    model.insertToBookmarks(QStringLiteral("https://example.com"), QStringLiteral("Example"), QStringLiteral("icon.png"));
    QCOMPARE(model.rowCount(), 1);
    QCOMPARE(model.data(model.index(0), Qt::UserRole).toString(), QStringLiteral("Example"));
    QCOMPARE(model.data(model.index(0), Qt::UserRole + 1).toString(), QStringLiteral("https://example.com"));
    QCOMPARE(model.data(model.index(0), Qt::UserRole + 2).toString(), QStringLiteral("icon.png"));

    BookmarksModel model2;
    QCOMPARE(model2.rowCount(), 1);
}

void Ut_BookmarksModel::testInsertEmptyIgnored()
{
    BookmarksModel model;
    model.insertToBookmarks(QString(), QStringLiteral("Title"));
    model.insertToBookmarks(QStringLiteral("https://example.com"), QString());
    QCOMPARE(model.rowCount(), 0);
}

void Ut_BookmarksModel::testRemove()
{
    BookmarksModel model;
    model.insertToBookmarks(QStringLiteral("https://example.com"), QStringLiteral("Example"));
    QCOMPARE(model.rowCount(), 1);
    model.removeFromBookmarks(QStringLiteral("https://example.com"));
    QCOMPARE(model.rowCount(), 0);
}

void Ut_BookmarksModel::testDataRoles()
{
    BookmarksModel model;
    model.insertToBookmarks(QStringLiteral("https://example.com"), QStringLiteral("Example"), QStringLiteral("fav.ico"));
    QModelIndex idx = model.index(0);
    QVERIFY(model.data(QModelIndex(), Qt::UserRole).isNull());
    QCOMPARE(model.data(idx, Qt::UserRole).toString(), QStringLiteral("Example"));
}

void Ut_BookmarksModel::testUpdateBookmark()
{
    BookmarksModel model;
    model.insertToBookmarks(QStringLiteral("https://old.com"), QStringLiteral("Old"), QStringLiteral("fav.ico"));
    QCOMPARE(model.rowCount(), 1);
    model.updateBookmark(QStringLiteral("https://old.com"), QStringLiteral("New"), QStringLiteral("https://new.com"), QStringLiteral("new.ico"));
    QCOMPARE(model.data(model.index(0), Qt::UserRole).toString(), QStringLiteral("New"));
    QCOMPARE(model.data(model.index(0), Qt::UserRole + 1).toString(), QStringLiteral("https://new.com"));
}

QTEST_MAIN(Ut_BookmarksModel)
#include "ut_bookmarksmodel.moc"
