#include "tabmodel.h"

#include <QDir>
#include <QSettings>
#include <QStandardPaths>

TabModel::TabModel(QObject* parent)
    : QAbstractListModel(parent)
    , m_currentIndex(-1)
    , m_defaultTabUrl(QStringLiteral("https://duckduckgo.com"))
{
    hash.insert(Qt::UserRole, QByteArray("url"));
    hash.insert(Qt::UserRole + 1, QByteArray("isPrivate"));
    hash.insert(Qt::UserRole + 2, QByteArray("title"));
    hash.insert(Qt::UserRole + 3, QByteArray("icon"));
    hash.insert(Qt::UserRole + 4, QByteArray("thumbPath"));
    loadState();
}

TabModel::~TabModel() = default;

void TabModel::addTab(QString url, bool isPrivate, bool activate)
{
    if (url.isEmpty()) {
        return;
    }

    const int newIndex = m_tabList.count();
    beginInsertRows(QModelIndex(), newIndex, newIndex);
    m_tabList.append({ url, isPrivate });
    endInsertRows();

    emit rowCountChanged();
    if (activate || m_currentIndex < 0) {
        setCurrentIndex(newIndex);
    } else {
        saveState();
    }
}

void TabModel::removeTab(int idx)
{
    if (idx < 0 || idx >= m_tabList.count()) {
        return;
    }

    const Tab closed = m_tabList.at(idx);
    if (!closed.isPrivate) {
        m_closedTabs.prepend(closed);
        while (m_closedTabs.count() > 10)
            m_closedTabs.removeLast();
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

void TabModel::closeOtherTabs(int idx)
{
    if (idx < 0 || idx >= m_tabList.count() || m_tabList.count() <= 1) {
        return;
    }

    for (int i = m_tabList.count() - 1; i >= 0; --i) {
        if (i == idx)
            continue;
        const Tab closed = m_tabList.at(i);
        if (!closed.isPrivate) {
            m_closedTabs.prepend(closed);
        }
    }
    while (m_closedTabs.count() > 10)
        m_closedTabs.removeLast();
    emit canReopenTabChanged();

    const Tab keep = m_tabList.at(idx);
    beginResetModel();
    m_tabList.clear();
    m_tabList.append(keep);
    m_currentIndex = 0;
    endResetModel();
    emit rowCountChanged();
    emit currentIndexChanged(m_currentIndex);
    saveState();
}

void TabModel::closeTabsToLeft(int idx)
{
    if (idx <= 0 || idx >= m_tabList.count()) {
        return;
    }
    for (int i = idx - 1; i >= 0; --i) {
        const Tab closed = m_tabList.at(i);
        if (!closed.isPrivate)
            m_closedTabs.prepend(closed);
    }
    while (m_closedTabs.count() > 10)
        m_closedTabs.removeLast();
    emit canReopenTabChanged();

    beginResetModel();
    m_tabList = m_tabList.mid(idx);
    m_currentIndex = 0;
    if (m_currentIndex >= m_tabList.count())
        m_currentIndex = m_tabList.count() - 1;
    endResetModel();
    emit rowCountChanged();
    emit currentIndexChanged(m_currentIndex);
    saveState();
}

void TabModel::closeTabsToRight(int idx)
{
    if (idx < 0 || idx >= m_tabList.count() - 1) {
        return;
    }
    for (int i = m_tabList.count() - 1; i > idx; --i) {
        const Tab closed = m_tabList.at(i);
        if (!closed.isPrivate)
            m_closedTabs.prepend(closed);
    }
    while (m_closedTabs.count() > 10)
        m_closedTabs.removeLast();
    emit canReopenTabChanged();

    beginResetModel();
    m_tabList = m_tabList.mid(0, idx + 1);
    if (m_currentIndex >= m_tabList.count())
        m_currentIndex = m_tabList.count() - 1;
    endResetModel();
    emit rowCountChanged();
    emit currentIndexChanged(m_currentIndex);
    saveState();
}

void TabModel::setTabMeta(int idx, const QString& title, const QString& icon)
{
    if (idx < 0 || idx >= m_tabList.count()) {
        return;
    }
    Tab& tab = m_tabList[idx];
    if (tab.title == title && tab.icon == icon) {
        return;
    }
    tab.title = title;
    tab.icon = icon;
    const QModelIndex modelIndex = index(idx);
    emit dataChanged(modelIndex, modelIndex, { Qt::UserRole + 2, Qt::UserRole + 3 });
    saveState();
}

void TabModel::setTabThumb(int idx, const QString& thumbPath)
{
    if (idx < 0 || idx >= m_tabList.count()) {
        return;
    }
    Tab& tab = m_tabList[idx];
    if (tab.thumbPath == thumbPath) {
        return;
    }
    tab.thumbPath = thumbPath;
    const QModelIndex modelIndex = index(idx);
    emit dataChanged(modelIndex, modelIndex, { Qt::UserRole + 4 });
    saveState();
}

QString TabModel::thumbDir() const
{
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::CacheLocation) + QStringLiteral("/thumbs");
    QDir().mkpath(dir);
    return dir;
}

void TabModel::duplicateTab(int idx)
{
    if (idx < 0 || idx >= m_tabList.count()) {
        return;
    }
    const Tab tab = m_tabList.at(idx);
    addTab(tab.url, tab.isPrivate, true);
}

void TabModel::moveTab(int from, int to)
{
    if (from < 0 || from >= m_tabList.count() || to < 0 || to >= m_tabList.count() || from == to) {
        return;
    }
    const int dest = to > from ? to + 1 : to;
    beginMoveRows(QModelIndex(), from, from, QModelIndex(), dest);
    m_tabList.move(from, to);
    endMoveRows();

    if (m_currentIndex == from) {
        m_currentIndex = to;
    } else if (from < m_currentIndex && to >= m_currentIndex) {
        m_currentIndex -= 1;
    } else if (from > m_currentIndex && to <= m_currentIndex) {
        m_currentIndex += 1;
    }
    emit currentIndexChanged(m_currentIndex);
    saveState();
}

void TabModel::closeAllTabs()
{
    if (m_tabList.isEmpty()) {
        return;
    }
    for (int i = m_tabList.count() - 1; i >= 0; --i) {
        const Tab& closed = m_tabList.at(i);
        if (!closed.isPrivate) {
            m_closedTabs.prepend(closed);
        }
    }
    while (m_closedTabs.count() > 10)
        m_closedTabs.removeLast();
    emit canReopenTabChanged();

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
    if (role == Qt::UserRole + 2) {
        return tab.title;
    }
    if (role == Qt::UserRole + 3) {
        return tab.icon;
    }
    if (role == Qt::UserRole + 4) {
        return tab.thumbPath;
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
        settings.setValue(QStringLiteral("title"), m_tabList.at(i).title);
        settings.setValue(QStringLiteral("icon"), m_tabList.at(i).icon);
        settings.setValue(QStringLiteral("thumbPath"), m_tabList.at(i).thumbPath);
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

    settings.beginWriteArray(QStringLiteral("closedTabs"));
    const int closedCount = qMin(m_closedTabs.count(), 10);
    for (int i = 0; i < closedCount; ++i) {
        settings.setArrayIndex(i);
        settings.setValue(QStringLiteral("url"), m_closedTabs.at(i).url);
        settings.setValue(QStringLiteral("title"), m_closedTabs.at(i).title);
        settings.setValue(QStringLiteral("icon"), m_closedTabs.at(i).icon);
    }
    settings.endArray();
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
            Tab tab;
            tab.url = url;
            tab.isPrivate = false;
            tab.title = settings.value(QStringLiteral("title")).toString();
            tab.icon = settings.value(QStringLiteral("icon")).toString();
            tab.thumbPath = settings.value(QStringLiteral("thumbPath")).toString();
            tabs.append(tab);
        }
    }
    settings.endArray();

    const int closedSize = settings.beginReadArray(QStringLiteral("closedTabs"));
    m_closedTabs.clear();
    for (int i = 0; i < closedSize && i < 10; ++i) {
        settings.setArrayIndex(i);
        Tab tab;
        tab.url = settings.value(QStringLiteral("url")).toString();
        tab.title = settings.value(QStringLiteral("title")).toString();
        tab.icon = settings.value(QStringLiteral("icon")).toString();
        tab.isPrivate = false;
        if (!tab.url.isEmpty()) {
            m_closedTabs.append(tab);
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
    emit canReopenTabChanged();

    saveState();
}
