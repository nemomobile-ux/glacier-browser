#ifndef HISTORYMODEL_H
#define HISTORYMODEL_H

#include <QAbstractListModel>
#include <QObject>

class HistoryModel : public QAbstractListModel {
    Q_OBJECT
    Q_PROPERTY(QString historySearch READ historySearch WRITE setHistorySearch NOTIFY historySearchChanged)
    Q_PROPERTY(QString periodFilter READ periodFilter WRITE setPeriodFilter NOTIFY periodFilterChanged)

    struct HistoryItem {
        QString title;
        QString url;
        qint64 timestamp = 0;
    };

public:
    explicit HistoryModel(QObject* parent = nullptr);

    Q_INVOKABLE void insertToHistory(QString url, QString title);
    Q_INVOKABLE void removeFromHistory(QString url);
    Q_INVOKABLE void clearHistory();
    Q_INVOKABLE void searchClear();
    Q_INVOKABLE void reload();

    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override { return hash; }

    QString historySearch() const { return m_historySearch; }
    QString periodFilter() const { return m_periodFilter; }
    int rowCount(const QModelIndex& parent = QModelIndex()) const override;

public slots:
    void setHistorySearch(QString historySearch);
    void setPeriodFilter(const QString& periodFilter);

signals:
    void historySearchChanged(QString historySearch);
    void periodFilterChanged();

private:
    qint64 periodMinTimestamp() const;
    QHash<int, QByteArray> hash;
    QString m_historySearch;
    QString m_periodFilter = QStringLiteral("all");
    QList<HistoryItem> m_historySearchResult;

    void p_setHistorySearch(QString historySearch);
};

#endif // HISTORYMODEL_H
