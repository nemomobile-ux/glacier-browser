#include "downloadmodel.h"

#include <QUrl>

#ifdef HAVE_NEMO_TRANSFERENGINE
#include <transferengineclient.h>
#include <transfertypes.h>
#endif

DownloadModel::DownloadModel(QObject* parent)
    : QAbstractListModel(parent)
{
#ifdef HAVE_NEMO_TRANSFERENGINE
    m_transferClient = new TransferEngineClient(this);
#endif
    loadState();
}

int DownloadModel::rowCount(const QModelIndex& parent) const
{
    if (parent.isValid()) {
        return 0;
    }
    return m_items.count();
}

QVariant DownloadModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_items.count()) {
        return {};
    }

    const DownloadItem& item = m_items.at(index.row());
    switch (role) {
    case FileNameRole:
        return item.fileName;
    case UrlRole:
        return item.url;
    case StateRole:
        return item.state;
    case ReceivedBytesRole:
        return item.receivedBytes;
    case TotalBytesRole:
        return item.totalBytes;
    case DownloadDirectoryRole:
        return item.downloadDirectory;
    case IsFinishedRole:
        return item.isFinished;
    case IsPausedRole:
        return item.isPaused;
    case MimeTypeRole:
        return item.mimeType;
    default:
        return {};
    }
}

QHash<int, QByteArray> DownloadModel::roleNames() const
{
    return {
        { FileNameRole, "fileName" },
        { UrlRole, "url" },
        { StateRole, "state" },
        { ReceivedBytesRole, "receivedBytes" },
        { TotalBytesRole, "totalBytes" },
        { DownloadDirectoryRole, "downloadDirectory" },
        { IsFinishedRole, "isFinished" },
        { IsPausedRole, "isPaused" },
        { MimeTypeRole, "mimeType" }
    };
}

int DownloadModel::activeCount() const
{
    int count = 0;
    for (const DownloadItem& item : m_items) {
        if (!item.isFinished) {
            ++count;
        }
    }
    return count;
}

void DownloadModel::acceptDownload(QQuickWebEngineDownloadRequest* download)
{
    if (download) {
        download->accept();
    }
}

void DownloadModel::addDownload(QQuickWebEngineDownloadRequest* download)
{
    if (!download) {
        return;
    }

    if (indexOfRequest(download) >= 0) {
        return;
    }

    DownloadItem item;
    item.request = download;
    item.fileName = download->downloadFileName();
    item.url = download->url().toString();
    item.mimeType = download->mimeType();
    item.state = static_cast<int>(download->state());
    item.receivedBytes = download->receivedBytes();
    item.totalBytes = download->totalBytes();
    item.downloadDirectory = download->downloadDirectory();
    item.isFinished = download->isFinished();
    item.isPaused = download->isPaused();

    const int row = m_items.count();
    beginInsertRows(QModelIndex(), row, row);
    m_items.append(item);
    endInsertRows();

#ifdef HAVE_NEMO_TRANSFERENGINE
    if (m_transferClient) {
        DownloadItem& stored = m_items[row];
        CallbackInterface callback(QStringLiteral("org.glacier.glacier_browser"),
            QStringLiteral("/"),
            QStringLiteral("org.glacier.browser"),
            QStringLiteral("cancelTransfer"),
            QStringLiteral("restartTransfer"));
        const QString mime = download->mimeType().isEmpty() ? QStringLiteral("application/octet-stream") : download->mimeType();
        stored.transferId = m_transferClient->createDownloadEvent(
            stored.fileName,
            QUrl(QStringLiteral("image://theme/icon-launcher-browser")),
            QUrl(QStringLiteral("image://theme/icon-m-download")),
            QUrl(stored.url),
            mime,
            stored.totalBytes,
            callback);
        if (stored.transferId >= 0) {
            m_transferClient->startTransfer(stored.transferId);
        }
    }
#endif

    emit activeCountChanged();
    saveState();

    connect(download, &QQuickWebEngineDownloadRequest::receivedBytesChanged, this, [this, download]() {
        updateItem(indexOfRequest(download));
    });
    connect(download, &QQuickWebEngineDownloadRequest::totalBytesChanged, this, [this, download]() {
        updateItem(indexOfRequest(download));
    });
    connect(download, &QQuickWebEngineDownloadRequest::stateChanged, this, [this, download]() {
        updateItem(indexOfRequest(download));
    });
    connect(download, &QQuickWebEngineDownloadRequest::isFinishedChanged, this, [this, download]() {
        updateItem(indexOfRequest(download));
    });
    connect(download, &QQuickWebEngineDownloadRequest::isPausedChanged, this, [this, download]() {
        updateItem(indexOfRequest(download));
    });

    download->accept();
}

void DownloadModel::updateItem(int row)
{
    if (row < 0 || row >= m_items.count()) {
        return;
    }

    DownloadItem& item = m_items[row];
    QQuickWebEngineDownloadRequest* download = item.request.data();
    if (!download) {
        return;
    }

    const bool wasFinished = item.isFinished;
    const bool wasPaused = item.isPaused;
    const int oldState = item.state;

    item.fileName = download->downloadFileName();
    item.url = download->url().toString();
    if (!download->mimeType().isEmpty()) {
        item.mimeType = download->mimeType();
    }
    item.state = static_cast<int>(download->state());
    item.receivedBytes = download->receivedBytes();
    item.totalBytes = download->totalBytes();
    item.downloadDirectory = download->downloadDirectory();
    item.isFinished = download->isFinished();
    item.isPaused = download->isPaused();

    const QModelIndex idx = index(row);
    emit dataChanged(idx, idx);
    emit activeCountChanged();
    if (wasFinished != item.isFinished || wasPaused != item.isPaused || oldState != item.state) {
        saveState();
    }
    if (!item.isFinished) {
        emit downloadProgress(item.fileName, item.receivedBytes, item.totalBytes);
#ifdef HAVE_NEMO_TRANSFERENGINE
        if (m_transferClient && item.transferId >= 0 && item.totalBytes > 0) {
            m_transferClient->updateTransferProgress(item.transferId,
                static_cast<qreal>(item.receivedBytes) / static_cast<qreal>(item.totalBytes));
        }
#endif
    }
    if (!wasFinished && item.isFinished) {
        const bool success = item.state == 2; // DownloadCompleted
#ifdef HAVE_NEMO_TRANSFERENGINE
        if (m_transferClient && item.transferId >= 0) {
            TransferEngineClient::Status status = success ? TransferEngineClient::TransferFinished
                                                          : (item.state == 3 ? TransferEngineClient::TransferCanceled
                                                                             : TransferEngineClient::TransferInterrupted);
            m_transferClient->finishTransfer(item.transferId, status, success ? QString() : item.fileName);
        }
#endif
        const QString fullPath = item.downloadDirectory.isEmpty()
            ? item.fileName
            : item.downloadDirectory + QStringLiteral("/") + item.fileName;
        emit downloadFinished(item.fileName, fullPath, success);
    }
}

int DownloadModel::indexOfRequest(QQuickWebEngineDownloadRequest* download) const
{
    for (int i = 0; i < m_items.count(); ++i) {
        if (m_items.at(i).request.data() == download) {
            return i;
        }
    }
    return -1;
}

void DownloadModel::cancel(int row)
{
    if (row < 0 || row >= m_items.count()) {
        return;
    }
    QQuickWebEngineDownloadRequest* download = m_items.at(row).request.data();
    if (download) {
        download->cancel();
    }
}

void DownloadModel::pause(int row)
{
    if (row < 0 || row >= m_items.count()) {
        return;
    }
    QQuickWebEngineDownloadRequest* download = m_items.at(row).request.data();
    if (download) {
        download->pause();
    }
}

void DownloadModel::resume(int row)
{
    if (row < 0 || row >= m_items.count()) {
        return;
    }
    QQuickWebEngineDownloadRequest* download = m_items.at(row).request.data();
    if (download) {
        download->resume();
    }
}

void DownloadModel::remove(int row)
{
    if (row < 0 || row >= m_items.count()) {
        return;
    }
    beginRemoveRows(QModelIndex(), row, row);
    m_items.removeAt(row);
    endRemoveRows();
    emit activeCountChanged();
    saveState();
}

void DownloadModel::retry(int row)
{
    if (row < 0 || row >= m_items.count()) {
        return;
    }
    DownloadItem& item = m_items[row];
    QQuickWebEngineDownloadRequest* download = item.request.data();
    if (download && !download->isFinished()) {
        if (download->isPaused()) {
            download->resume();
        }
        return;
    }
    const QString url = item.url;
    if (!url.isEmpty()) {
        beginRemoveRows(QModelIndex(), row, row);
        m_items.removeAt(row);
        endRemoveRows();
        emit activeCountChanged();
        saveState();
        emit retryRequested(url);
    }
}

void DownloadModel::clearFinished()
{
    for (int i = m_items.count() - 1; i >= 0; --i) {
        if (m_items.at(i).isFinished) {
            beginRemoveRows(QModelIndex(), i, i);
            m_items.removeAt(i);
            endRemoveRows();
        }
    }
    emit activeCountChanged();
    saveState();
}

void DownloadModel::cancelByTransferId(int transferId)
{
    for (int i = 0; i < m_items.count(); ++i) {
        if (m_items.at(i).transferId == transferId) {
            cancel(i);
            return;
        }
    }
}

void DownloadModel::restartByTransferId(int transferId)
{
    for (int i = 0; i < m_items.count(); ++i) {
        if (m_items.at(i).transferId == transferId) {
            retry(i);
            return;
        }
    }
}

void DownloadModel::saveState() const
{
    QSettings settings;
    settings.beginWriteArray(QStringLiteral("downloads"));
    const int maxItems = 50;
    const int start = m_items.count() > maxItems ? m_items.count() - maxItems : 0;
    int saved = 0;
    for (int i = start; i < m_items.count(); ++i) {
        const DownloadItem& item = m_items.at(i);
        settings.setArrayIndex(saved);
        settings.setValue(QStringLiteral("fileName"), item.fileName);
        settings.setValue(QStringLiteral("url"), item.url);
        settings.setValue(QStringLiteral("mimeType"), item.mimeType);
        settings.setValue(QStringLiteral("state"), item.state);
        settings.setValue(QStringLiteral("receivedBytes"), item.receivedBytes);
        settings.setValue(QStringLiteral("totalBytes"), item.totalBytes);
        settings.setValue(QStringLiteral("downloadDirectory"), item.downloadDirectory);
        settings.setValue(QStringLiteral("isFinished"), item.isFinished);
        settings.setValue(QStringLiteral("isPaused"), item.isPaused);
        ++saved;
    }
    settings.endArray();
}

void DownloadModel::loadState()
{
    QSettings settings;
    const int count = settings.beginReadArray(QStringLiteral("downloads"));
    QList<DownloadItem> loaded;
    for (int i = 0; i < count; ++i) {
        settings.setArrayIndex(i);
        DownloadItem item;
        item.fileName = settings.value(QStringLiteral("fileName")).toString();
        item.url = settings.value(QStringLiteral("url")).toString();
        item.mimeType = settings.value(QStringLiteral("mimeType")).toString();
        item.state = settings.value(QStringLiteral("state")).toInt();
        item.receivedBytes = settings.value(QStringLiteral("receivedBytes")).toLongLong();
        item.totalBytes = settings.value(QStringLiteral("totalBytes")).toLongLong();
        item.downloadDirectory = settings.value(QStringLiteral("downloadDirectory")).toString();
        item.isFinished = settings.value(QStringLiteral("isFinished")).toBool();
        item.isPaused = settings.value(QStringLiteral("isPaused")).toBool();
        if (!item.fileName.isEmpty()) {
            if (!item.isFinished) {
                item.isFinished = true;
                item.isPaused = false;
                item.state = 4; // Interrupted
            }
            loaded.append(item);
        }
    }
    settings.endArray();

    if (!loaded.isEmpty()) {
        beginResetModel();
        m_items = loaded;
        endResetModel();
    }
}
