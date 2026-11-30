#include "tabmodel.h"

#include <QSettings>

TabModel::TabModel(QObject* parent)
    : QAbstractListModel(parent)
    , m_currentIndex(-1)
    , m_defaultTabUrl(QStringLiteral("https://duckduckgo.com"))
{
    hash.insert(Qt::UserRole, QByteArray("url"));
    hash.insert(Qt::UserRole + 1, QByteArray("isPrivate"));
    loadState();
}

TabModel::~TabModel() = default;

void TabModel::addTab(QString url, bool isPrivate)
{
    if (url.isEmpty()) {
        return;
    }

    const int newIndex = m_tabList.count();
    beginInsertRows(QModelIndex(), newIndex, newIndex);
    m_tabList.append({ url, isPrivate });
    endInsertRows();

    emit rowCountChanged();
    setCurrentIndex(newIndex);
    saveState();
}

void TabModel::removeTab(int idx)
{
    if (idx < 0 || idx >= m_tabList.count()) {
        return;
    }

    const Tab closed = m_tabList.at(idx);
    if (!closed.isPrivate) {
        m_closedTabs.prepend(closed);
        while (m_closedTabs.count() > 10) m_closedTabs.removeLast();
        emit canReopenTabChanged();
    }

    beginRemoveRows(QModelIndex(), idx, idx);
    m_tabList.removeAt(idx);
    endRemoveRows();
    emit rowCountChanged();

    if (m_tabList.isEmpty()) {
        addTab(m_defaultTabUrl.isEmpty() ? QStringLiteral("https://duckduckgo.com") : m_defaultTabUrl);
        return;
    }

    int newIndex = m_currentIndex;
    if (idx < m_currentIndex) {
        newIndex = m_currentIndex - 1;
    } else if (idx == m_currentIndex) {
        newIndex = qMin(idx, m_tabList.count() - 1);
    }

    if (newIndex != m_currentIndex) {
        m_currentIndex = newIndex;
        emit currentIndexChanged(m_currentIndex);
    }

    saveState();
}

void TabModel::changeTab(int idx, QString url)
{
    if (idx < 0 || idx >= m_tabList.count() || url.isEmpty()) {
        return;
    }

    if (m_tabList.at(idx).url == url) {
        return;
    }

    m_tabList[idx].url = url;
    const QModelIndex modelIndex = index(idx);
    emit dataChanged(modelIndex, modelIndex, { Qt::UserRole });
    emit tabChanged(idx, url);
    saveState();
}

void TabModel::reopenLastTab()
{
    if (m_closedTabs.isEmpty()) {
        return;
    }
    const Tab tab = m_closedTabs.takeFirst();
    emit canReopenTabChanged();
    addTab(tab.url, tab.isPrivate);
}

void TabModel::closeAllTabs()
{
    if (m_tabList.isEmpty()) {
        return;
    }
    beginResetModel();
    m_tabList.clear();
    m_currentIndex = -1;
    endResetModel();
    emit rowCountChanged();
    addTab(m_defaultTabUrl.isEmpty() ? QStringLiteral("https://duckduckgo.com") : m_defaultTabUrl);
}

QVariant TabModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_tabList.count()) {
        return QVariant();
    }

    const Tab& tab = m_tabList.at(index.row());
    if (role == Qt::UserRole) {
        return tab.url;
    }
    if (role == Qt::UserRole + 1) {
        return tab.isPrivate;
    }

    return QVariant();
}

int TabModel::rowCount(const QModelIndex& parent) const
{
    if (parent.isValid()) {
        return 0;
    }
    return m_tabList.count();
}

void TabModel::setCurrentIndex(int idx)
{
    if (idx < -1 || idx >= m_tabList.count() || idx == m_currentIndex) {
        return;
    }

    m_currentIndex = idx;
    emit currentIndexChanged(m_currentIndex);
    saveState();
}

void TabModel::setDefaultTabUrl(const QString& url)
{
    const QString trimmed = url.trimmed();
    if (trimmed.isEmpty() || trimmed == m_defaultTabUrl) {
        return;
    }
    m_defaultTabUrl = trimmed;
    emit defaultTabUrlChanged();
}

void TabModel::saveState()
{
    QSettings settings;
    int savedIndex = 0;
    int savedCurrentIndex = -1;
    settings.beginWriteArray(QStringLiteral("tabs"));
    for (int i = 0; i < m_tabList.count(); ++i) {
        if (m_tabList.at(i).isPrivate) {
            continue;
        }
        settings.setArrayIndex(savedIndex);
        settings.setValue(QStringLiteral("url"), m_tabList.at(i).url);
        if (i == m_currentIndex) {
            savedCurrentIndex = savedIndex;
        }
        ++savedIndex;
    }
    settings.endArray();
    if (savedCurrentIndex < 0 && savedIndex > 0) {
        savedCurrentIndex = qBound(0, m_currentIndex, savedIndex - 1);
    }
    settings.setValue(QStringLiteral("currentTabIndex"), savedCurrentIndex);
}

void TabModel::loadState()
{
    QSettings settings;
    const int size = settings.beginReadArray(QStringLiteral("tabs"));
    QList<Tab> tabs;
    tabs.reserve(size);
    for (int i = 0; i < size; ++i) {
        settings.setArrayIndex(i);
        const QString url = settings.value(QStringLiteral("url")).toString();
        if (!url.isEmpty()) {
            tabs.append({ url, false });
        }
    }
    settings.endArray();

    if (tabs.isEmpty()) {
        tabs.append({ m_defaultTabUrl.isEmpty() ? QStringLiteral("https://duckduckgo.com") : m_defaultTabUrl, false });
    }

    beginResetModel();
    m_tabList = tabs;
    m_currentIndex = qBound(0, settings.value(QStringLiteral("currentTabIndex"), 0).toInt(), m_tabList.count() - 1);
    endResetModel();

    saveState();
}
