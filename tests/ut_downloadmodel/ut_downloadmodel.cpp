#include <QCoreApplication>
#include <QSettings>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest/QtTest>

#include "downloadmodel.h"

class Ut_DownloadModel : public QObject {
    Q_OBJECT

private slots:
    void initTestCase();
    void cleanup();
    void testEmptyModel();
    void testRoleNames();
    void testInvalidOperations();
    void testDataInvalidIndex();
};

static QTemporaryDir* s_configDir = nullptr;

void Ut_DownloadModel::initTestCase()
{
    s_configDir = new QTemporaryDir();
    QVERIFY(s_configDir->isValid());
    QCoreApplication::setOrganizationName(QStringLiteral("NemoMobile"));
    QCoreApplication::setApplicationName(QStringLiteral("glacier-browser-test"));
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, s_configDir->path());
}

void Ut_DownloadModel::cleanup()
{
    QSettings settings;
    settings.clear();
    settings.sync();
}

void Ut_DownloadModel::testEmptyModel()
{
    DownloadModel model;
    QCOMPARE(model.rowCount(), 0);
    QCOMPARE(model.activeCount(), 0);
}

void Ut_DownloadModel::testRoleNames()
{
    DownloadModel model;
    const auto roles = model.roleNames();
    QCOMPARE(roles.value(DownloadModel::FileNameRole), QByteArray("fileName"));
    QCOMPARE(roles.value(DownloadModel::UrlRole), QByteArray("url"));
    QCOMPARE(roles.value(DownloadModel::StateRole), QByteArray("state"));
    QCOMPARE(roles.value(DownloadModel::ReceivedBytesRole), QByteArray("receivedBytes"));
    QCOMPARE(roles.value(DownloadModel::TotalBytesRole), QByteArray("totalBytes"));
    QCOMPARE(roles.value(DownloadModel::IsFinishedRole), QByteArray("isFinished"));
    QCOMPARE(roles.value(DownloadModel::IsPausedRole), QByteArray("isPaused"));
}

void Ut_DownloadModel::testInvalidOperations()
{
    DownloadModel model;
    model.cancel(-1);
    model.cancel(0);
    model.pause(0);
    model.resume(0);
    model.remove(0);
    QCOMPARE(model.rowCount(), 0);
}

void Ut_DownloadModel::testDataInvalidIndex()
{
    DownloadModel model;
    QVERIFY(!model.data(QModelIndex(), DownloadModel::FileNameRole).isValid());
    QVERIFY(!model.data(model.index(0), DownloadModel::FileNameRole).isValid());
}

QTEST_MAIN(Ut_DownloadModel)
#include "ut_downloadmodel.moc"
