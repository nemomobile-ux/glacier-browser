#include "browseradaptor.h"

#include <QDBusConnection>
#include <QQuickWindow>

BrowserAdaptor::BrowserAdaptor(QQuickWindow* window)
    : QDBusAbstractAdaptor(window)
    , m_window(window)
{
    QDBusConnection::sessionBus().registerObject(QStringLiteral("/"), window, QDBusConnection::ExportAdaptors);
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
