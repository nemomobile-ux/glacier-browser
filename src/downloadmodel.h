#ifndef DOWNLOADMODEL_H
#define DOWNLOADMODEL_H

#include <QAbstractListModel>
#include <QObject>
#include <QPointer>
#include <QQuickWebEngineDownloadRequest>
#include <QSettings>

class DownloadModel : public QAbstractListModel {
    Q_OBJECT
    Q_PROPERTY(int activeCount READ activeCount NOTIFY activeCountChanged)

public:
    enum Roles {
        FileNameRole = Qt::UserRole + 1,
        UrlRole,
        StateRole,
        ReceivedBytesRole,
        TotalBytesRole,
        DownloadDirectoryRole,
        IsFinishedRole,
        IsPausedRole
    };

    explicit DownloadModel(QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    int activeCount() const;

    Q_INVOKABLE void acceptDownload(QQuickWebEngineDownloadRequest* download);
    Q_INVOKABLE void cancel(int row);
    Q_INVOKABLE void pause(int row);
    Q_INVOKABLE void resume(int row);
    Q_INVOKABLE void remove(int row);

public slots:
    void addDownload(QQuickWebEngineDownloadRequest* download);

signals:
    void activeCountChanged();

private:
    struct DownloadItem {
        QPointer<QQuickWebEngineDownloadRequest> request;
        QString fileName;
        QString url;
        int state = 0;
        qint64 receivedBytes = 0;
        qint64 totalBytes = 0;
        QString downloadDirectory;
        bool isFinished = false;
        bool isPaused = false;
    };

    void updateItem(int row);
    int indexOfRequest(QQuickWebEngineDownloadRequest* download) const;
    void saveState() const;
    void loadState();

    QList<DownloadItem> m_items;
};
#endif // DOWNLOADMODEL_H
