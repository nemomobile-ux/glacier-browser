#ifndef BOOKMARKSMODEL_H
#define BOOKMARKSMODEL_H

#include <QAbstractListModel>
#include <QObject>

class BookmarksModel : public QAbstractListModel {
    Q_OBJECT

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

    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override { return hash; }
    int rowCount(const QModelIndex& parent = QModelIndex()) const override;

private:
    QHash<int, QByteArray> hash;
    QList<BookmarksItem> m_bookmarksSearchResult;
};

#endif // BOOKMARKSMODEL_H
