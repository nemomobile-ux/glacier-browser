#include "historymodel.h"
#include "dbadapter.h"

#include <QDate>
#include <QDateTime>
#include <QDebug>
#include <QSqlError>
#include <QSqlQuery>
#include <QTime>

HistoryModel::HistoryModel(QObject* parent)
    : QAbstractListModel(parent)
{
    hash.insert(Qt::UserRole, QByteArray("title"));
    hash.insert(Qt::UserRole + 1, QByteArray("url"));
    hash.insert(Qt::UserRole + 2, QByteArray("timestamp"));
    hash.insert(Qt::UserRole + 3, QByteArray("section"));
}

static QString historySection(qint64 timestamp)
{
    if (timestamp <= 0) {
        return QStringLiteral("Unknown");
    }
    const QDate date = QDateTime::fromMSecsSinceEpoch(timestamp).date();
    const QDate today = QDate::currentDate();
    if (date == today) {
        return QStringLiteral("Today");
    }
    if (date == today.addDays(-1)) {
        return QStringLiteral("Yesterday");
    }
    if (date >= today.addDays(-7)) {
        return QStringLiteral("Last 7 days");
    }
    if (date >= today.addDays(-30)) {
        return QStringLiteral("Last 30 days");
    }
    return QStringLiteral("Older");
}

QVariant HistoryModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() >= m_historySearchResult.count()) {
        return QVariant();
    }

    const HistoryItem& item = m_historySearchResult.at(index.row());
    switch (role) {
    case Qt::UserRole:
        return item.title;
    case Qt::UserRole + 1:
        return item.url;
    case Qt::UserRole + 2:
        return item.timestamp;
    case Qt::UserRole + 3:
        return historySection(item.timestamp);
    default:
        return QVariant();
    }
}

int HistoryModel::rowCount(const QModelIndex& parent) const
{
    if (parent.isValid()) {
        return 0;
    }
    return m_historySearchResult.count();
}

qint64 HistoryModel::periodMinTimestamp() const
{
    const QDate today = QDate::currentDate();
    if (m_periodFilter == QStringLiteral("today")) {
        return QDateTime(today, QTime(0, 0)).toMSecsSinceEpoch();
    }
    if (m_periodFilter == QStringLiteral("week")) {
        return QDateTime(today.addDays(-7), QTime(0, 0)).toMSecsSinceEpoch();
    }
    if (m_periodFilter == QStringLiteral("month")) {
        return QDateTime(today.addDays(-30), QTime(0, 0)).toMSecsSinceEpoch();
    }
    return 0;
}

void HistoryModel::setHistorySearch(QString historySearch)
{
    if (historySearch == m_historySearch) {
        return;
    }

    m_historySearch = historySearch;
    emit historySearchChanged(m_historySearch);

    if (m_historySearch.length() > 2) {
        p_setHistorySearch(m_historySearch);
    } else {
        reload();
    }
}

void HistoryModel::setPeriodFilter(const QString& periodFilter)
{
    const QString normalized = periodFilter.trimmed().toLower();
    if (m_periodFilter == normalized) {
        return;
    }
    m_periodFilter = normalized;
    emit periodFilterChanged();
    if (m_historySearch.length() > 2) {
        p_setHistorySearch(m_historySearch);
    } else {
        reload();
    }
}

void HistoryModel::p_setHistorySearch(QString historySearch)
{
    beginResetModel();
    m_historySearchResult.clear();

    QSqlQuery query(DbAdapter::instance().database());
    const qint64 minTs = periodMinTimestamp();
    QString sql = QStringLiteral("SELECT title, url, timestamp FROM history "
                                 "WHERE (`title` LIKE :pattern OR `url` LIKE :pattern)");
    if (minTs > 0) {
        sql += QStringLiteral(" AND timestamp >= :minTs");
    }
    sql += QStringLiteral(" ORDER BY timestamp DESC, id DESC");
    query.prepare(sql);
    query.bindValue(QStringLiteral(":pattern"), QStringLiteral("%") + historySearch + QStringLiteral("%"));
    if (minTs > 0) {
        query.bindValue(QStringLiteral(":minTs"), minTs);
    }

    if (!query.exec()) {
        qWarning() << "Failed to search history:" << query.lastError().text();
    } else {
        while (query.next()) {
            HistoryItem item;
            item.title = query.value(0).toString();
            item.url = query.value(1).toString();
            item.timestamp = query.value(2).toLongLong();
            m_historySearchResult.append(item);
        }
    }

    endResetModel();
}

void HistoryModel::insertToHistory(QString url, QString title)
{
    if (url.isEmpty() || title.isEmpty()) {
        return;
    }

    // A page visited again keeps one row, with the title and the time of the last visit
    QSqlQuery query(DbAdapter::instance().database());
    query.prepare(QStringLiteral("DELETE FROM history WHERE `url` = :url"));
    query.bindValue(QStringLiteral(":url"), url);
    if (!query.exec()) {
        qWarning() << "Failed to remove the old history entry:" << query.lastError().text();
    }

    query.prepare(QStringLiteral("INSERT INTO history (`title`, `url`, `timestamp`) "
                                 "VALUES (:title, :url, :timestamp)"));
    query.bindValue(QStringLiteral(":title"), title);
    query.bindValue(QStringLiteral(":url"), url);
    query.bindValue(QStringLiteral(":timestamp"), QDateTime::currentDateTime().toMSecsSinceEpoch());

    if (!query.exec()) {
        qWarning() << "Failed to insert history entry:" << query.lastError().text();
    }
}

void HistoryModel::removeFromHistory(QString url)
{
    if (url.isEmpty()) {
        return;
    }

    QSqlQuery query(DbAdapter::instance().database());
    query.prepare(QStringLiteral("DELETE FROM history WHERE `url` = :url"));
    query.bindValue(QStringLiteral(":url"), url);

    if (!query.exec()) {
        qWarning() << "Failed to remove history entry:" << query.lastError().text();
        return;
    }

    if (m_historySearch.length() > 2) {
        p_setHistorySearch(m_historySearch);
    } else {
        for (int i = m_historySearchResult.count() - 1; i >= 0; --i) {
            if (m_historySearchResult.at(i).url == url) {
                beginRemoveRows(QModelIndex(), i, i);
                m_historySearchResult.removeAt(i);
                endRemoveRows();
            }
        }
        if (m_historySearchResult.isEmpty()) {
            reload();
        }
    }
}

void HistoryModel::searchClear()
{
    if (m_historySearchResult.isEmpty()) {
        return;
    }
    beginResetModel();
    m_historySearchResult.clear();
    endResetModel();
}

void HistoryModel::reload()
{
    beginResetModel();
    m_historySearchResult.clear();

    QSqlQuery query(DbAdapter::instance().database());
    const qint64 minTs = periodMinTimestamp();
    if (minTs > 0) {
        query.prepare(QStringLiteral("SELECT title, url, timestamp FROM history WHERE timestamp >= :minTs ORDER BY timestamp DESC, id DESC"));
        query.bindValue(QStringLiteral(":minTs"), minTs);
        if (!query.exec()) {
            qWarning() << "Failed to load history:" << query.lastError().text();
            endResetModel();
            return;
        }
    } else {
        if (!query.exec(QStringLiteral("SELECT title, url, timestamp FROM history ORDER BY timestamp DESC, id DESC"))) {
            qWarning() << "Failed to load history:" << query.lastError().text();
            endResetModel();
            return;
        }
    }

    while (query.next()) {
        HistoryItem item;
        item.title = query.value(0).toString();
        item.url = query.value(1).toString();
        item.timestamp = query.value(2).toLongLong();
        m_historySearchResult.append(item);
    }

    endResetModel();
}

void HistoryModel::clearHistory()
{
    QSqlQuery query(DbAdapter::instance().database());
    if (!query.exec(QStringLiteral("DELETE FROM history"))) {
        qWarning() << "Failed to clear history:" << query.lastError().text();
        return;
    }

    beginResetModel();
    m_historySearchResult.clear();
    endResetModel();
}
