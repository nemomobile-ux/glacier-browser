#include "browsersettings.h"

#include <QGuiApplication>
#include <QQuickWebEngineDownloadRequest>
#include <QQuickWebEngineProfile>
#include <QScreen>
#include <QSettings>
#include <QStandardPaths>
#include <QtMath>

BrowserSettings::BrowserSettings(QObject* parent)
    : QObject(parent)
{
    QSettings settings;
    m_userAgentMode = settings.value(QStringLiteral("userAgentMode"), QStringLiteral("auto")).toString();
    applyUserAgent();

    QQuickWebEngineProfile* profile = QQuickWebEngineProfile::defaultProfile();
    profile->setDownloadPath(QStandardPaths::writableLocation(QStandardPaths::DownloadLocation));
    connect(profile, &QQuickWebEngineProfile::downloadRequested, this, [](QQuickWebEngineDownloadRequest* download) {
        if (download) {
            download->accept();
        }
    });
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
    QQuickWebEngineProfile::defaultProfile()->setHttpUserAgent(resolveUserAgent());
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
