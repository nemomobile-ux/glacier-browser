#include "tabmodel.h"

#include <QSettings>

TabModel::TabModel(QObject* parent)
    : QAbstractListModel(parent)
    , m_currentIndex(-1)
    , m_defaultTabUrl(QStringLiteral("https://duckduckgo.com"))
{
    hash.insert(Qt::UserRole, QByteArray("url"));
    loadState();
}

TabModel::~TabModel() = default;

void TabModel::addTab(QString url)
{
    if (url.isEmpty()) {
        return;
    }

    const int newIndex = m_tabList.count();
    beginInsertRows(QModelIndex(), newIndex, newIndex);
    m_tabList.append(url);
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

    if (m_tabList.at(idx) == url) {
        return;
    }

    m_tabList[idx] = url;
    const QModelIndex modelIndex = index(idx);
    emit dataChanged(modelIndex, modelIndex, { Qt::UserRole });
    emit tabChanged(idx, url);
    saveState();
}

QVariant TabModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_tabList.count()) {
        return QVariant();
    }

    if (role == Qt::UserRole) {
        return m_tabList.at(index.row());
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
    settings.beginWriteArray(QStringLiteral("tabs"));
    for (int i = 0; i < m_tabList.count(); ++i) {
        settings.setArrayIndex(i);
        settings.setValue(QStringLiteral("url"), m_tabList.at(i));
    }
    settings.endArray();
    settings.setValue(QStringLiteral("currentTabIndex"), m_currentIndex);
}

void TabModel::loadState()
{
    QSettings settings;
    const int size = settings.beginReadArray(QStringLiteral("tabs"));
    QList<QString> tabs;
    tabs.reserve(size);
    for (int i = 0; i < size; ++i) {
        settings.setArrayIndex(i);
        const QString url = settings.value(QStringLiteral("url")).toString();
        if (!url.isEmpty()) {
            tabs.append(url);
        }
    }
    settings.endArray();

    if (tabs.isEmpty()) {
        tabs.append(m_defaultTabUrl.isEmpty() ? QStringLiteral("https://duckduckgo.com") : m_defaultTabUrl);
    }

    beginResetModel();
    m_tabList = tabs;
    m_currentIndex = qBound(0, settings.value(QStringLiteral("currentTabIndex"), 0).toInt(), m_tabList.count() - 1);
    endResetModel();

    saveState();
}
