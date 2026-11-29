#include "dbadapter.h"

#include <QCoreApplication>
#include <QDebug>
#include <QDir>
#include <QFileInfo>
#include <QMutexLocker>
#include <QSqlError>
#include <QSqlQuery>
#include <QStandardPaths>

DbAdapter::DbAdapter(QObject* parent)
    : QObject(parent)
{
    QMutexLocker locker(&m_lock);

    const QString dataDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dataDir);
    const QString dbPath = dataDir + QStringLiteral("/db.sql");

    m_db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"));
    m_db.setDatabaseName(dbPath);

    if (!m_db.open()) {
        qWarning() << "Failed to open browser database:" << m_db.lastError().text();
        return;
    }

    initDB();
}

DbAdapter::~DbAdapter()
{
    if (m_db.isOpen()) {
        m_db.close();
    }
}

DbAdapter& DbAdapter::instance()
{
    static DbAdapter* s_instance = nullptr;
    if (!s_instance) {
        s_instance = new DbAdapter(QCoreApplication::instance());
    }
    return *s_instance;
}

QSqlDatabase& DbAdapter::database()
{
    return m_db;
}

void DbAdapter::initDB()
{
    QSqlQuery query(m_db);
    if (!query.exec(QStringLiteral(
            "CREATE TABLE IF NOT EXISTS `history` ("
            "`id` INTEGER PRIMARY KEY AUTOINCREMENT, "
            "`title` TEXT, "
            "`url` TEXT, "
            "`timestamp` INTEGER)"))) {
        qWarning() << "Failed to create history table:" << query.lastError().text();
    }

    if (!query.exec(QStringLiteral(
            "CREATE TABLE IF NOT EXISTS `bookmarks` ("
            "`id` INTEGER PRIMARY KEY AUTOINCREMENT, "
            "`title` TEXT, "
            "`url` TEXT, "
            "`favicon` TEXT, "
            "`timestamp` INTEGER)"))) {
        qWarning() << "Failed to create bookmarks table:" << query.lastError().text();
    }
}
