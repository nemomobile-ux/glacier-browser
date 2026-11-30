#include <QSettings>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest/QtTest>

#include "tabmodel.h"

class Ut_TabModel : public QObject {
    Q_OBJECT

private slots:
    void initTestCase();
    void cleanup();
    void testInitialState();
    void testAddTab();
    void testAddEmptyTabIgnored();
    void testRemoveTab();
    void testRemoveLastTabCreatesDefault();
    void testChangeTab();
    void testCurrentIndex();
    void testPrivateTabNotSaved();
    void testDefaultTabUrl();
    void testDataRoles();
    void testReopenClosedTab();
    void testCloseAllTabs();
    void testCloseOtherTabs();
    void testDuplicateTab();
    void testMoveTab();
    void testBackgroundTab();
    void testCloseTabsToSides();
    void testTabMeta();
    void testClosedTabsPersistence();
};

static QTemporaryDir* s_configDir = nullptr;

void Ut_TabModel::initTestCase()
{
    s_configDir = new QTemporaryDir();
    QVERIFY(s_configDir->isValid());
    QCoreApplication::setOrganizationName(QStringLiteral("NemoMobile"));
    QCoreApplication::setApplicationName(QStringLiteral("glacier-browser-test"));
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, s_configDir->path());
}

void Ut_TabModel::cleanup()
{
    QSettings settings;
    settings.clear();
    settings.sync();
}

void Ut_TabModel::testInitialState()
{
    TabModel model;
    QCOMPARE(model.rowCount(), 1);
    QCOMPARE(model.currentIndex(), 0);
    QCOMPARE(model.data(model.index(0), Qt::UserRole).toString(), QStringLiteral("https://duckduckgo.com"));
    QCOMPARE(model.data(model.index(0), Qt::UserRole + 1).toBool(), false);
}

void Ut_TabModel::testAddTab()
{
    TabModel model;
    QSignalSpy rowSpy(&model, &TabModel::rowCountChanged);
    QSignalSpy idxSpy(&model, &TabModel::currentIndexChanged);

    model.addTab(QStringLiteral("https://example.com"));

    QCOMPARE(model.rowCount(), 2);
    QCOMPARE(model.currentIndex(), 1);
    QCOMPARE(model.data(model.index(1), Qt::UserRole).toString(), QStringLiteral("https://example.com"));
    QVERIFY(rowSpy.count() >= 1);
    QVERIFY(idxSpy.count() >= 1);
}

void Ut_TabModel::testAddEmptyTabIgnored()
{
    TabModel model;
    model.addTab(QString());
    QCOMPARE(model.rowCount(), 1);
}

void Ut_TabModel::testRemoveTab()
{
    TabModel model;
    model.addTab(QStringLiteral("https://example.com"));
    model.addTab(QStringLiteral("https://nemomobile.net"));
    QCOMPARE(model.rowCount(), 3);

    model.removeTab(1);
    QCOMPARE(model.rowCount(), 2);
    QCOMPARE(model.data(model.index(1), Qt::UserRole).toString(), QStringLiteral("https://nemomobile.net"));
}

void Ut_TabModel::testRemoveLastTabCreatesDefault()
{
    TabModel model;
    model.removeTab(0);
    QCOMPARE(model.rowCount(), 1);
    QCOMPARE(model.data(model.index(0), Qt::UserRole).toString(), model.defaultTabUrl());
}

void Ut_TabModel::testChangeTab()
{
    TabModel model;
    QSignalSpy changedSpy(&model, &TabModel::tabChanged);
    model.changeTab(0, QStringLiteral("https://nemomobile.net"));
    QCOMPARE(model.data(model.index(0), Qt::UserRole).toString(), QStringLiteral("https://nemomobile.net"));
    QCOMPARE(changedSpy.count(), 1);
}

void Ut_TabModel::testCurrentIndex()
{
    TabModel model;
    model.addTab(QStringLiteral("https://example.com"));
    model.setCurrentIndex(0);
    QCOMPARE(model.currentIndex(), 0);
    model.setCurrentIndex(5);
    QCOMPARE(model.currentIndex(), 0);
}

void Ut_TabModel::testPrivateTabNotSaved()
{
    TabModel model;
    model.addTab(QStringLiteral("https://private.example"), true);
    QCOMPARE(model.rowCount(), 2);
    QCOMPARE(model.data(model.index(1), Qt::UserRole + 1).toBool(), true);
    model.saveState();

    TabModel restored;
    QCOMPARE(restored.rowCount(), 1);
    QCOMPARE(restored.data(restored.index(0), Qt::UserRole).toString(), QStringLiteral("https://duckduckgo.com"));
}

void Ut_TabModel::testDefaultTabUrl()
{
    TabModel model;
    QSignalSpy spy(&model, &TabModel::defaultTabUrlChanged);
    model.setDefaultTabUrl(QStringLiteral("https://example.com"));
    QCOMPARE(model.defaultTabUrl(), QStringLiteral("https://example.com"));
    QCOMPARE(spy.count(), 1);
}

void Ut_TabModel::testDataRoles()
{
    TabModel model;
    model.addTab(QStringLiteral("https://example.com"), true);
    QModelIndex idx = model.index(1);
    QCOMPARE(model.data(idx, Qt::UserRole).toString(), QStringLiteral("https://example.com"));
    QCOMPARE(model.data(idx, Qt::UserRole + 1).toBool(), true);
    QVERIFY(!model.data(QModelIndex(), Qt::UserRole).isValid());
}

void Ut_TabModel::testReopenClosedTab()
{
    TabModel model;
    model.addTab(QStringLiteral("https://example.com"));
    QCOMPARE(model.rowCount(), 2);
    QVERIFY(!model.canReopenTab());

    model.removeTab(1);
    QCOMPARE(model.rowCount(), 1);
    QVERIFY(model.canReopenTab());

    model.reopenLastTab();
    QCOMPARE(model.rowCount(), 2);
    QCOMPARE(model.data(model.index(1), Qt::UserRole).toString(), QStringLiteral("https://example.com"));
    QVERIFY(!model.canReopenTab());
}

void Ut_TabModel::testCloseAllTabs()
{
    TabModel model;
    model.addTab(QStringLiteral("https://a.com"));
    model.addTab(QStringLiteral("https://b.com"));
    QCOMPARE(model.rowCount(), 3);

    model.closeAllTabs();
    QCOMPARE(model.rowCount(), 1);
    QCOMPARE(model.data(model.index(0), Qt::UserRole).toString(), model.defaultTabUrl());
}

void Ut_TabModel::testCloseOtherTabs()
{
    TabModel model;
    model.addTab(QStringLiteral("https://a.com"));
    model.addTab(QStringLiteral("https://b.com"));
    QCOMPARE(model.rowCount(), 3);
    model.closeOtherTabs(1);
    QCOMPARE(model.rowCount(), 1);
    QCOMPARE(model.data(model.index(0), Qt::UserRole).toString(), QStringLiteral("https://a.com"));
}

void Ut_TabModel::testDuplicateTab()
{
    TabModel model;
    model.addTab(QStringLiteral("https://a.com"));
    QCOMPARE(model.rowCount(), 2);
    model.duplicateTab(1);
    QCOMPARE(model.rowCount(), 3);
    QCOMPARE(model.data(model.index(2), Qt::UserRole).toString(), QStringLiteral("https://a.com"));
}

void Ut_TabModel::testMoveTab()
{
    TabModel model;
    model.addTab(QStringLiteral("https://a.com"));
    model.addTab(QStringLiteral("https://b.com"));
    model.moveTab(2, 1);
    QCOMPARE(model.data(model.index(1), Qt::UserRole).toString(), QStringLiteral("https://b.com"));
    QCOMPARE(model.data(model.index(2), Qt::UserRole).toString(), QStringLiteral("https://a.com"));
}

void Ut_TabModel::testBackgroundTab()
{
    TabModel model;
    model.addTab(QStringLiteral("https://a.com"), false, false);
    QCOMPARE(model.rowCount(), 2);
    QCOMPARE(model.currentIndex(), 0);
}

void Ut_TabModel::testCloseTabsToSides()
{
    TabModel model;
    model.addTab(QStringLiteral("https://a.com"));
    model.addTab(QStringLiteral("https://b.com"));
    model.addTab(QStringLiteral("https://c.com"));
    model.closeTabsToLeft(2);
    QCOMPARE(model.rowCount(), 2);
    QCOMPARE(model.data(model.index(0), Qt::UserRole).toString(), QStringLiteral("https://b.com"));

    model.closeTabsToRight(0);
    QCOMPARE(model.rowCount(), 1);
    QCOMPARE(model.data(model.index(0), Qt::UserRole).toString(), QStringLiteral("https://b.com"));
}

void Ut_TabModel::testTabMeta()
{
    TabModel model;
    model.addTab(QStringLiteral("https://a.com"));
    model.setTabMeta(1, QStringLiteral("Title"), QStringLiteral("icon.png"));
    QCOMPARE(model.data(model.index(1), Qt::UserRole + 2).toString(), QStringLiteral("Title"));
    QCOMPARE(model.data(model.index(1), Qt::UserRole + 3).toString(), QStringLiteral("icon.png"));
}

void Ut_TabModel::testClosedTabsPersistence()
{
    {
        TabModel model;
        model.addTab(QStringLiteral("https://a.com"));
        model.addTab(QStringLiteral("https://b.com"));
        model.removeTab(2);
        QVERIFY(model.canReopenTab());
    }
    {
        TabModel model;
        QVERIFY(model.canReopenTab());
        model.reopenLastTab();
        QCOMPARE(model.data(model.index(model.rowCount() - 1), Qt::UserRole).toString(), QStringLiteral("https://b.com"));
    }
}

QTEST_MAIN(Ut_TabModel)
#include "ut_tabmodel.moc"
