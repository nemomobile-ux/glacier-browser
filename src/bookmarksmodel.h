#ifndef BOOKMARKSMODEL_H
#define BOOKMARKSMODEL_H

#include <QAbstractListModel>
#include <QObject>

class BookmarksModel : public QAbstractListModel {
    Q_OBJECT
    Q_PROPERTY(QString filter READ filter WRITE setFilter NOTIFY filterChanged)

    struct BookmarksItem {
        QString title;
        QString url;
        QString favicon;
    };

public:
    explicit BookmarksModel(QObject* parent = nullptr);

    Q_INVOKABLE void insertToBookmarks(QString url = "", QString title = "", QString favicon = "");
    Q_INVOKABLE void removeFromBookmarks(QString url = "");
    Q_INVOKABLE void updateBookmark(const QString& oldUrl, const QString& title, const QString& url, const QString& favicon = QString());
    Q_INVOKABLE bool exportToHtml(const QString& path = QString());
    Q_INVOKABLE bool importFromHtml(const QString& path = QString());
    Q_INVOKABLE QString defaultBookmarksPath() const;

    QString filter() const { return m_filter; }
    void setFilter(const QString& filter);

    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override { return hash; }
    int rowCount(const QModelIndex& parent = QModelIndex()) const override;

signals:
    void filterChanged();

private:
    void rebuild();

    QHash<int, QByteArray> hash;
    QList<BookmarksItem> m_allBookmarks;
    QList<BookmarksItem> m_bookmarksSearchResult;
    QString m_filter;
};

#endif // BOOKMARKSMODEL_H
