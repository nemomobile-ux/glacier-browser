#ifndef BROWSERSETTINGS_H
#define BROWSERSETTINGS_H

#include <QObject>
#include <QPointer>

#include "downloadmodel.h"

class QQuickWebEngineDownloadRequest;

class BrowserSettings : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString userAgentMode READ userAgentMode WRITE setUserAgentMode NOTIFY userAgentModeChanged)
    Q_PROPERTY(DownloadModel* downloadModel READ downloadModel WRITE setDownloadModel NOTIFY downloadModelChanged)
    Q_PROPERTY(bool openAfterDownload READ openAfterDownload WRITE setOpenAfterDownload NOTIFY openAfterDownloadChanged)
    Q_PROPERTY(bool askDownloadLocation READ askDownloadLocation WRITE setAskDownloadLocation NOTIFY askDownloadLocationChanged)

public:
    explicit BrowserSettings(QObject* parent = nullptr);

    static void setUpDefaultProfile();

    QString userAgentMode() const { return m_userAgentMode; }
    Q_INVOKABLE void setUserAgentMode(const QString& mode);
    Q_INVOKABLE void applyUserAgent();

    DownloadModel* downloadModel() const { return m_downloadModel; }
    void setDownloadModel(DownloadModel* model);

    bool openAfterDownload() const { return m_openAfterDownload; }
    Q_INVOKABLE void setOpenAfterDownload(bool enabled);
    bool askDownloadLocation() const { return m_askDownloadLocation; }
    Q_INVOKABLE void setAskDownloadLocation(bool enabled);

    Q_INVOKABLE void acceptPendingDownload(const QString& directory, const QString& fileName);
    Q_INVOKABLE void rejectPendingDownload();

    Q_INVOKABLE void clearCookies();
    Q_INVOKABLE void clearCache();
    Q_INVOKABLE void clearBrowsingData();

    Q_INVOKABLE int sitePermission(const QString& origin, int feature) const;
    Q_INVOKABLE void setSitePermission(const QString& origin, int feature, bool allowed);
    Q_INVOKABLE void copyToClipboard(const QString& text) const;
    Q_INVOKABLE bool share(const QString& url, const QString& title = QString());

signals:
    void userAgentModeChanged();
    void downloadModelChanged();
    void openAfterDownloadChanged();
    void askDownloadLocationChanged();
    void downloadPromptRequested(const QString& suggestedName, const QString& suggestedDir, const QString& mimeType);

private:
    QString resolveUserAgent() const;
    QString m_userAgentMode;
    DownloadModel* m_downloadModel = nullptr;
    bool m_openAfterDownload = false;
    bool m_askDownloadLocation = false;
    QPointer<QQuickWebEngineDownloadRequest> m_pendingDownload;
};

#endif // BROWSERSETTINGS_H
