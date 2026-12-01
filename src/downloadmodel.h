#ifndef DOWNLOADMODEL_H
#define DOWNLOADMODEL_H

#include <QAbstractListModel>
#include <QObject>
#include <QPointer>
#include <QQuickWebEngineDownloadRequest>
#include <QSettings>

#ifdef HAVE_NEMO_TRANSFERENGINE
class TransferEngineClient;
#endif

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
        IsPausedRole,
        MimeTypeRole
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
    Q_INVOKABLE void retry(int row);
    Q_INVOKABLE void clearFinished();
    Q_INVOKABLE void cancelByTransferId(int transferId);
    Q_INVOKABLE void restartByTransferId(int transferId);

public slots:
    void addDownload(QQuickWebEngineDownloadRequest* download);

signals:
    void activeCountChanged();
    void retryRequested(const QString& url);
    void downloadFinished(const QString& fileName, const QString& path, bool success);
    void downloadProgress(const QString& fileName, qint64 received, qint64 total);

private:
    struct DownloadItem {
        QPointer<QQuickWebEngineDownloadRequest> request;
        QString fileName;
        QString url;
        QString mimeType;
        int state = 0;
        qint64 receivedBytes = 0;
        qint64 totalBytes = 0;
        QString downloadDirectory;
        bool isFinished = false;
        bool isPaused = false;
        int transferId = -1;
    };

    void updateItem(int row);
    int indexOfRequest(QQuickWebEngineDownloadRequest* download) const;
    void saveState() const;
    void loadState();

    QList<DownloadItem> m_items;
#ifdef HAVE_NEMO_TRANSFERENGINE
    TransferEngineClient* m_transferClient = nullptr;
#endif
};
#endif // DOWNLOADMODEL_H
