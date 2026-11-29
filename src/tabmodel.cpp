#include "tabmodel.h"

TabModel::TabModel(QObject* parent)
    : QAbstractListModel(parent)
    , m_currentIndex(-1)
{
    hash.insert(Qt::UserRole, QByteArray("url"));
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
        if (m_currentIndex != -1) {
            m_currentIndex = -1;
            emit currentIndexChanged(m_currentIndex);
        }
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
}
