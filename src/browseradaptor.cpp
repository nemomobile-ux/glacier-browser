#include "browseradaptor.h"

#include <QDBusConnection>
#include <QQuickWindow>

BrowserAdaptor::BrowserAdaptor(QQuickWindow* window)
    : QDBusAbstractAdaptor(window)
    , m_window(window)
{
    auto bus = QDBusConnection::sessionBus();
    bus.registerService(QStringLiteral("org.glacier.glacier_browser"));
    bus.registerObject(QStringLiteral("/"), window, QDBusConnection::ExportAdaptors);
}

void BrowserAdaptor::openUrl(const QString& url)
{
    if (!url.trimmed().isEmpty()) {
        emit urlRequested(url.trimmed());
    }
    activate();
}

void BrowserAdaptor::activate()
{
    emit activateRequested();
    if (m_window) {
        m_window->raise();
        m_window->requestActivate();
    }
}

void BrowserAdaptor::cancelTransfer(int transferId)
{
    emit transferCancelRequested(transferId);
}

void BrowserAdaptor::restartTransfer(int transferId)
{
    emit transferRestartRequested(transferId);
}
