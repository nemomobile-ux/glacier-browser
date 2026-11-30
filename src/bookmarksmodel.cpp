#include "bookmarksmodel.h"
#include "dbadapter.h"

#include <QDateTime>
#include <QDebug>
#include <QSqlError>
#include <QSqlQuery>

BookmarksModel::BookmarksModel(QObject* parent)
    : QAbstractListModel(parent)
{
    hash.insert(Qt::UserRole, QByteArray("title"));
    hash.insert(Qt::UserRole + 1, QByteArray("url"));
    hash.insert(Qt::UserRole + 2, QByteArray("favicon"));

    QSqlQuery query(DbAdapter::instance().database());
    if (!query.exec(QStringLiteral("SELECT DISTINCT title, url, favicon FROM bookmarks ORDER BY id ASC"))) {
        qWarning() << "Failed to load bookmarks:" << query.lastError().text();
    }

    m_allBookmarks.clear();
    while (query.next()) {
        BookmarksItem item;
        item.title = query.value(0).toString();
        item.url = query.value(1).toString();
        item.favicon = query.value(2).toString();
        m_allBookmarks.append(item);
    }

    rebuild();
}

void BookmarksModel::setFilter(const QString& filter)
{
    if (m_filter == filter) {
        return;
    }
    m_filter = filter;
    emit filterChanged();
    rebuild();
}

void BookmarksModel::rebuild()
{
    beginResetModel();
    m_bookmarksSearchResult.clear();
    const QString needle = m_filter.trimmed();
    for (const BookmarksItem& item : m_allBookmarks) {
        if (needle.isEmpty()
            || item.title.contains(needle, Qt::CaseInsensitive)
            || item.url.contains(needle, Qt::CaseInsensitive)) {
            m_bookmarksSearchResult.append(item);
        }
    }
    endResetModel();
}

QVariant BookmarksModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() >= m_bookmarksSearchResult.count()) {
        return QVariant();
    }

    const BookmarksItem& item = m_bookmarksSearchResult.at(index.row());
    switch (role) {
    case Qt::UserRole:
        return item.title;
    case Qt::UserRole + 1:
        return item.url;
    case Qt::UserRole + 2:
        return item.favicon;
    default:
        return QVariant();
    }
}

int BookmarksModel::rowCount(const QModelIndex& parent) const
{
    if (parent.isValid()) {
        return 0;
    }
    return m_bookmarksSearchResult.count();
}

void BookmarksModel::insertToBookmarks(QString url, QString title, QString favicon)
{
    if (url.isEmpty() || title.isEmpty()) {
        return;
    }

    QSqlQuery query(DbAdapter::instance().database());
    query.prepare(QStringLiteral("INSERT INTO bookmarks (`title`, `url`, `favicon`, `timestamp`) "
                                 "VALUES (:title, :url, :favicon, :timestamp)"));
    query.bindValue(QStringLiteral(":title"), title);
    query.bindValue(QStringLiteral(":url"), url);
    query.bindValue(QStringLiteral(":favicon"), favicon);
    query.bindValue(QStringLiteral(":timestamp"), QDateTime::currentDateTime().toMSecsSinceEpoch());

    if (!query.exec()) {
        qWarning() << "Failed to insert bookmark:" << query.lastError().text();
        return;
    }

    BookmarksItem item;
    item.title = title;
    item.url = url;
    item.favicon = favicon;
    m_allBookmarks.append(item);
    rebuild();
}

void BookmarksModel::removeFromBookmarks(QString url)
{
    if (url.isEmpty()) {
        return;
    }

    QSqlQuery query(DbAdapter::instance().database());
    query.prepare(QStringLiteral("DELETE FROM bookmarks WHERE `url` = :url"));
    query.bindValue(QStringLiteral(":url"), url);

    if (!query.exec()) {
        qWarning() << "Failed to remove bookmark:" << query.lastError().text();
        return;
    }

    for (int i = m_allBookmarks.count() - 1; i >= 0; --i) {
        if (m_allBookmarks.at(i).url == url) {
            m_allBookmarks.removeAt(i);
        }
    }
    rebuild();
}

void BookmarksModel::updateBookmark(const QString& oldUrl, const QString& title, const QString& url, const QString& favicon)
{
    if (oldUrl.isEmpty() || title.isEmpty() || url.isEmpty()) {
        return;
    }

    QSqlQuery query(DbAdapter::instance().database());
    query.prepare(QStringLiteral("UPDATE bookmarks SET title = :title, url = :url, favicon = :favicon WHERE url = :oldUrl"));
    query.bindValue(QStringLiteral(":title"), title);
    query.bindValue(QStringLiteral(":url"), url);
    query.bindValue(QStringLiteral(":favicon"), favicon);
    query.bindValue(QStringLiteral(":oldUrl"), oldUrl);
    if (!query.exec()) {
        qWarning() << "Failed to update bookmark:" << query.lastError().text();
        return;
    }

    for (int i = 0; i < m_allBookmarks.count(); ++i) {
        if (m_allBookmarks.at(i).url == oldUrl) {
            m_allBookmarks[i].title = title;
            m_allBookmarks[i].url = url;
            m_allBookmarks[i].favicon = favicon;
            break;
        }
    }
    rebuild();
}
