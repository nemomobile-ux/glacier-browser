#ifndef BROWSERADAPTOR_H
#define BROWSERADAPTOR_H

#include <QDBusAbstractAdaptor>
#include <QObject>

class QQuickWindow;

class BrowserAdaptor : public QDBusAbstractAdaptor {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.glacier.browser")

public:
    explicit BrowserAdaptor(QQuickWindow* window);

public slots:
    void openUrl(const QString& url);
    void activate();
    void cancelTransfer(int transferId);
    void restartTransfer(int transferId);

signals:
    void urlRequested(const QString& url);
    void activateRequested();
    void transferCancelRequested(int transferId);
    void transferRestartRequested(int transferId);

private:
    QQuickWindow* m_window;
};

#endif // BROWSERADAPTOR_H
