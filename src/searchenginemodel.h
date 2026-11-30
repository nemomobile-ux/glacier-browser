#ifndef SEARCHENGINEMODEL_H
#define SEARCHENGINEMODEL_H

#include <QAbstractListModel>
#include <QNetworkAccessManager>
#include <QObject>

class QNetworkReply;

class SearchEngineModel : public QAbstractListModel {
    Q_OBJECT
    Q_PROPERTY(int defaultIndex READ defaultIndex WRITE setDefaultIndex NOTIFY defaultIndexChanged)
    Q_PROPERTY(QString defaultSearchUrl READ defaultSearchUrl NOTIFY defaultIndexChanged)
    Q_PROPERTY(QString defaultHomeUrl READ defaultHomeUrl NOTIFY defaultIndexChanged)

public:
    struct SearchEngine {
        QString name;
        QString urlTemplate;
        QString keyword;
    };

    explicit SearchEngineModel(QObject* parent = nullptr);

    Q_INVOKABLE void addEngine(const QString& name, const QString& urlTemplate, const QString& keyword = QString());
    Q_INVOKABLE bool addEngineFromOpenSearch(const QString& xml);
    Q_INVOKABLE void addEngineFromOpenSearchUrl(const QString& url);
    Q_INVOKABLE void removeEngine(int index);
    Q_INVOKABLE void updateEngine(int index, const QString& name, const QString& urlTemplate, const QString& keyword = QString());
    Q_INVOKABLE void moveEngine(int from, int to);
    Q_INVOKABLE void setDefaultIndex(int index);
    Q_INVOKABLE QString searchUrl(const QString& query) const;
    Q_INVOKABLE QString resolveInput(const QString& input) const;
    Q_INVOKABLE QString defaultHomeUrl() const;

    int defaultIndex() const { return m_defaultIndex; }
    QString defaultSearchUrl() const;

    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override { return m_roles; }
    int rowCount(const QModelIndex& parent = QModelIndex()) const override;

signals:
    void defaultIndexChanged(int index);
    void openSearchImportFinished(bool success, const QString& name);

private slots:
    void handleOpenSearchReply(QNetworkReply* reply);

private:
    void load();
    void save() const;
    void ensureDefaultEngines();

    QList<SearchEngine> m_engines;
    QHash<int, QByteArray> m_roles;
    int m_defaultIndex;
    QNetworkAccessManager m_network;
};

#endif // SEARCHENGINEMODEL_H
