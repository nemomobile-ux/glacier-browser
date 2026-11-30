#ifndef BROWSERSETTINGS_H
#define BROWSERSETTINGS_H

#include <QObject>

class BrowserSettings : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString userAgentMode READ userAgentMode WRITE setUserAgentMode NOTIFY userAgentModeChanged)

public:
    explicit BrowserSettings(QObject* parent = nullptr);

    QString userAgentMode() const { return m_userAgentMode; }
    Q_INVOKABLE void setUserAgentMode(const QString& mode);
    Q_INVOKABLE void applyUserAgent();

signals:
    void userAgentModeChanged();

private:
    QString resolveUserAgent() const;
    QString m_userAgentMode;
};

#endif // BROWSERSETTINGS_H
