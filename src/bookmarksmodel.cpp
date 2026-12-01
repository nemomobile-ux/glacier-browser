#include "bookmarksmodel.h"
#include "dbadapter.h"

#include <QDateTime>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QRegularExpression>
#include <QSet>
#include <QSqlError>
#include <QSqlQuery>
#include <QStandardPaths>
#include <QTextStream>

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

QString BookmarksModel::defaultBookmarksPath() const
{
    QString dir = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    if (dir.isEmpty()) {
        dir = QStandardPaths::writableLocation(QStandardPaths::HomeLocation);
    }
    QDir().mkpath(dir);
    return dir + QStringLiteral("/glacier-browser-bookmarks.html");
}

bool BookmarksModel::exportToHtml(const QString& path)
{
    const QString outPath = path.isEmpty() ? defaultBookmarksPath() : path;
    QFile file(outPath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate)) {
        qWarning() << "Failed to export bookmarks:" << outPath << file.errorString();
        return false;
    }

    QTextStream out(&file);
    out.setEncoding(QStringConverter::Utf8);
    out << "<!DOCTYPE NETSCAPE-Bookmark-file-1>\n";
    out << "<META HTTP-EQUIV=\"Content-Type\" CONTENT=\"text/html; charset=UTF-8\">\n";
    out << "<TITLE>Bookmarks</TITLE>\n<H1>Bookmarks</H1>\n<DL><p>\n";
    for (const BookmarksItem& item : m_allBookmarks) {
        QString title = item.title.toHtmlEscaped();
        QString url = item.url.toHtmlEscaped();
        QString icon = item.favicon.toHtmlEscaped();
        out << "    <DT><A HREF=\"" << url << "\"";
        if (!icon.isEmpty()) {
            out << " ICON=\"" << icon << "\"";
        }
        out << ">" << title << "</A>\n";
    }
    out << "</DL><p>\n";
    file.close();
    return true;
}

bool BookmarksModel::importFromHtml(const QString& path)
{
    const QString inPath = path.isEmpty() ? defaultBookmarksPath() : path;
    QFile file(inPath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qWarning() << "Failed to import bookmarks:" << inPath << file.errorString();
        return false;
    }

    const QString content = QString::fromUtf8(file.readAll());
    file.close();

    QRegularExpression re(QString("<A\\s+[^>]*HREF\\s*=\\s*\"([^\"]+)\"[^>]*>(.*?)</A>"),
        QRegularExpression::CaseInsensitiveOption | QRegularExpression::DotMatchesEverythingOption);
    QRegularExpression iconRe(QString("\\bICON\\s*=\\s*\"([^\"]*)\""),
        QRegularExpression::CaseInsensitiveOption);

    QSet<QString> existing;
    for (const BookmarksItem& item : m_allBookmarks) {
        existing.insert(item.url);
    }

    bool changed = false;
    QSqlDatabase db = DbAdapter::instance().database();
    db.transaction();

    QRegularExpressionMatchIterator it = re.globalMatch(content);
    while (it.hasNext()) {
        const QRegularExpressionMatch m = it.next();
        QString url = m.captured(1).trimmed();
        QString title = m.captured(2).trimmed();
        title.replace(QRegularExpression(QStringLiteral("<[^>]+>")), QString());
        title = title.trimmed();

        QString icon;
        const QRegularExpressionMatch im = iconRe.match(m.captured(0));
        if (im.hasMatch()) {
            icon = im.captured(1).trimmed();
        }

        if (url.isEmpty() || title.isEmpty() || existing.contains(url)) {
            continue;
        }

        QSqlQuery query(db);
        query.prepare(QStringLiteral("INSERT INTO bookmarks (`title`, `url`, `favicon`, `timestamp`) "
                                     "VALUES (:title, :url, :favicon, :timestamp)"));
        query.bindValue(QStringLiteral(":title"), title);
        query.bindValue(QStringLiteral(":url"), url);
        query.bindValue(QStringLiteral(":favicon"), icon);
        query.bindValue(QStringLiteral(":timestamp"), QDateTime::currentDateTime().toMSecsSinceEpoch());
        if (!query.exec()) {
            qWarning() << "Failed to import bookmark:" << query.lastError().text();
            continue;
        }

        BookmarksItem item;
        item.title = title;
        item.url = url;
        item.favicon = icon;
        m_allBookmarks.append(item);
        existing.insert(url);
        changed = true;
    }

    db.commit();
    if (changed) {
        rebuild();
    }
    return true;
}
