#include "browsersettings.h"
#include "downloadmodel.h"

#include <QClipboard>
#include <QGuiApplication>

#ifdef HAVE_NEMO_TRANSFERENGINE
#include <QDBusConnection>
#include <QVariantMap>
#include <sharingcontenthints.h>
#include <sharingmethodinfo.h>
#include <sharingpluginloader.h>
#include <transferengineinterface.h>
#endif
#include <QQuickWebEngineDownloadRequest>
#include <QQuickWebEngineProfile>
#include <QScreen>
#include <QSettings>
#include <QStandardPaths>
#include <QWebEngineCookieStore>
#include <QtMath>

BrowserSettings::BrowserSettings(QObject* parent)
    : QObject(parent)
{
    QSettings settings;
    m_userAgentMode = settings.value(QStringLiteral("userAgentMode"), QStringLiteral("auto")).toString();
    m_openAfterDownload = settings.value(QStringLiteral("openAfterDownload"), false).toBool();
    m_askDownloadLocation = settings.value(QStringLiteral("askDownloadLocation"), false).toBool();
    applyUserAgent();

    QQuickWebEngineProfile* profile = QQuickWebEngineProfile::defaultProfile();
    if (profile) {
        profile->setDownloadPath(QStandardPaths::writableLocation(QStandardPaths::DownloadLocation));
        connect(profile, &QQuickWebEngineProfile::downloadRequested, this, [this](QQuickWebEngineDownloadRequest* download) {
            if (!download) {
                return;
            }
            if (m_askDownloadLocation) {
                m_pendingDownload = download;
                const QString suggestedName = download->downloadFileName();
                const QString suggestedDir = download->downloadDirectory();
                const QString mime = download->mimeType();
                emit downloadPromptRequested(suggestedName, suggestedDir, mime);
                return;
            }
            if (m_downloadModel) {
                m_downloadModel->addDownload(download);
            } else {
                download->accept();
            }
        });
    }
}

void BrowserSettings::setUpDefaultProfile()
{
    // The default profile of Qt 6 is off the record. Keep the cookies, local storage and cache of normal tabs on disk,
    // under the storage name that Qt 5 used for it.
    QQuickWebEngineProfile* profile = QQuickWebEngineProfile::defaultProfile();
    profile->setStorageName(QStringLiteral("Default"));
    profile->setOffTheRecord(false);
}

void BrowserSettings::setUserAgentMode(const QString& mode)
{
    QString normalized = mode.trimmed().toLower();
    if (normalized != QStringLiteral("auto") && normalized != QStringLiteral("mobile") && normalized != QStringLiteral("desktop")) {
        normalized = QStringLiteral("auto");
    }
    if (normalized == m_userAgentMode) {
        return;
    }

    m_userAgentMode = normalized;
    QSettings settings;
    settings.setValue(QStringLiteral("userAgentMode"), m_userAgentMode);
    emit userAgentModeChanged();
    applyUserAgent();
}

void BrowserSettings::applyUserAgent()
{
    QQuickWebEngineProfile* profile = QQuickWebEngineProfile::defaultProfile();
    if (profile) {
        profile->setHttpUserAgent(resolveUserAgent());
    }
}

void BrowserSettings::setDownloadModel(DownloadModel* model)
{
    if (m_downloadModel == model) {
        return;
    }
    m_downloadModel = model;
    emit downloadModelChanged();
}

void BrowserSettings::setOpenAfterDownload(bool enabled)
{
    if (m_openAfterDownload == enabled) {
        return;
    }
    m_openAfterDownload = enabled;
    QSettings settings;
    settings.setValue(QStringLiteral("openAfterDownload"), m_openAfterDownload);
    emit openAfterDownloadChanged();
}

void BrowserSettings::setAskDownloadLocation(bool enabled)
{
    if (m_askDownloadLocation == enabled) {
        return;
    }
    m_askDownloadLocation = enabled;
    QSettings settings;
    settings.setValue(QStringLiteral("askDownloadLocation"), m_askDownloadLocation);
    emit askDownloadLocationChanged();
}

void BrowserSettings::acceptPendingDownload(const QString& directory, const QString& fileName)
{
    QQuickWebEngineDownloadRequest* download = m_pendingDownload.data();
    m_pendingDownload.clear();
    if (!download) {
        return;
    }
    if (!directory.trimmed().isEmpty()) {
        download->setDownloadDirectory(directory.trimmed());
    }
    if (!fileName.trimmed().isEmpty()) {
        download->setDownloadFileName(fileName.trimmed());
    }
    if (m_downloadModel) {
        m_downloadModel->addDownload(download);
    } else {
        download->accept();
    }
}

void BrowserSettings::rejectPendingDownload()
{
    QQuickWebEngineDownloadRequest* download = m_pendingDownload.data();
    m_pendingDownload.clear();
    if (download) {
        download->cancel();
    }
}

void BrowserSettings::clearCookies()
{
    QQuickWebEngineProfile* profile = QQuickWebEngineProfile::defaultProfile();
    if (profile && profile->cookieStore()) {
        profile->cookieStore()->deleteAllCookies();
    }
}

void BrowserSettings::clearCache()
{
    QQuickWebEngineProfile* profile = QQuickWebEngineProfile::defaultProfile();
    if (profile) {
        profile->clearHttpCache();
    }
}

void BrowserSettings::clearBrowsingData()
{
    clearCookies();
    clearCache();
}

int BrowserSettings::sitePermission(const QString& origin, int feature) const
{
    QSettings settings;
    const QString key = QStringLiteral("permissions/%1/%2").arg(origin, QString::number(feature));
    if (!settings.contains(key)) {
        return -1;
    }
    return settings.value(key).toBool() ? 1 : 0;
}

void BrowserSettings::setSitePermission(const QString& origin, int feature, bool allowed)
{
    QSettings settings;
    const QString key = QStringLiteral("permissions/%1/%2").arg(origin, QString::number(feature));
    settings.setValue(key, allowed);
}

void BrowserSettings::copyToClipboard(const QString& text) const
{
    if (QClipboard* clipboard = QGuiApplication::clipboard()) {
        clipboard->setText(text);
    }
}

bool BrowserSettings::share(const QString& url, const QString& title)
{
    copyToClipboard(url);

#ifdef HAVE_NEMO_TRANSFERENGINE
    auto* loader = new SharingPluginLoader(this);
    connect(loader, &SharingPluginLoader::sharingMethodsInfoReady, this, [this, loader, url, title]() {
        const QList<SharingMethodInfo> methods = loader->sharingMethods();
        QString serviceId;
        for (const SharingMethodInfo& m : methods) {
            const QStringList caps = m.capabilities();
            for (const QString& cap : caps) {
                if (cap.startsWith(QStringLiteral("text/x-url")) || cap.startsWith(QStringLiteral("text/*"))
                    || cap.startsWith(QStringLiteral("*"))) {
                    serviceId = m.methodId();
                    break;
                }
            }
            if (!serviceId.isEmpty())
                break;
        }

        if (!serviceId.isEmpty()) {
            TransferEngineInterface te(QStringLiteral("org.nemo.transferengine"),
                QStringLiteral("/org/nemo/transferengine"),
                QDBusConnection::sessionBus());
            QVariantMap content;
            content.insert(QStringLiteral("data"), url);
            content.insert(QStringLiteral("name"), title.isEmpty() ? url : title);
            content.insert(QStringLiteral("type"), QStringLiteral("text/x-url"));
            QVariantMap userData;
            userData.insert(QStringLiteral("title"), title.isEmpty() ? url : title);
            te.uploadMediaItemContent(content, serviceId, userData);
        }
        loader->deleteLater();
    });
    connect(loader, &SharingPluginLoader::pluginsChanged, loader, [loader]() {
        SharingContentHints hints;
        loader->querySharingMethods(hints);
    });

    SharingContentHints hints;
    loader->querySharingMethods(hints);
    return true;
#else
    return false;
#endif
}

QString BrowserSettings::resolveUserAgent() const
{
    bool mobile = true;
    if (m_userAgentMode == QStringLiteral("desktop")) {
        mobile = false;
    } else if (m_userAgentMode == QStringLiteral("mobile")) {
        mobile = true;
    } else {
        if (QScreen* screen = QGuiApplication::primaryScreen()) {
            const QSizeF physicalSize = screen->physicalSize();
            if (physicalSize.width() > 0 && physicalSize.height() > 0) {
                const qreal diagonalInches = qSqrt(qreal(physicalSize.width()) * physicalSize.width()
                                                 + qreal(physicalSize.height()) * physicalSize.height())
                    / 25.4;
                mobile = diagonalInches <= 12.0;
            }
        }
    }

    if (mobile) {
        return QStringLiteral("Mozilla/5.0 (Linux; Mobile) AppleWebKit/537.36 "
                              "(KHTML, like Gecko) Chrome/120.0.0.0 Mobile Safari/537.36");
    }

    return QStringLiteral("Mozilla/5.0 (X11; Linux x86_64) AppleWebKit/537.36 "
                          "(KHTML, like Gecko) Chrome/120.0.0.0 Safari/537.36");
}
