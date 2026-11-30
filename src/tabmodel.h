#ifndef TABMODEL_H
#define TABMODEL_H

#include <QAbstractListModel>
#include <QObject>

class TabModel : public QAbstractListModel {
    Q_OBJECT
    Q_PROPERTY(int currentIndex READ currentIndex WRITE setCurrentIndex NOTIFY currentIndexChanged)
    Q_PROPERTY(int rowCount READ rowCount NOTIFY rowCountChanged)
    Q_PROPERTY(QString defaultTabUrl READ defaultTabUrl WRITE setDefaultTabUrl NOTIFY defaultTabUrlChanged)
    Q_PROPERTY(bool canReopenTab READ canReopenTab NOTIFY canReopenTabChanged)

public:
    struct Tab {
        QString url;
        bool isPrivate = false;
    };

    explicit TabModel(QObject* parent = nullptr);
    ~TabModel() override;

    Q_INVOKABLE void addTab(QString url, bool isPrivate = false, bool activate = true);
    Q_INVOKABLE void removeTab(int idx);
    Q_INVOKABLE void closeOtherTabs(int idx);
    Q_INVOKABLE void duplicateTab(int idx);
    Q_INVOKABLE void moveTab(int from, int to);
    Q_INVOKABLE void changeTab(int idx, QString url);
    Q_INVOKABLE void reopenLastTab();
    Q_INVOKABLE void closeAllTabs();
    Q_INVOKABLE int currentIndex() const { return m_currentIndex; }
    Q_INVOKABLE bool canReopenTab() const { return !m_closedTabs.isEmpty(); }
    Q_INVOKABLE void saveState();

    QString defaultTabUrl() const { return m_defaultTabUrl; }
    void setDefaultTabUrl(const QString& url);

    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override { return hash; }
    int rowCount(const QModelIndex& parent = QModelIndex()) const override;

public slots:
    void setCurrentIndex(int idx);

signals:
    void currentIndexChanged(int idx);
    void rowCountChanged();
    void tabChanged(int idx, QString url);
    void defaultTabUrlChanged();
    void canReopenTabChanged();

private:
    void loadState();

    QList<Tab> m_tabList;
    QList<Tab> m_closedTabs;
    QHash<int, QByteArray> hash;
    int m_currentIndex;
    QString m_defaultTabUrl;
};

#endif // TABMODEL_H
