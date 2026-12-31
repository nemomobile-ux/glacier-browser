#include "searchenginemodel.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QSettings>
#include <QUrl>
#include <QUrlQuery>
#include <QXmlStreamReader>

SearchEngineModel::SearchEngineModel(QObject* parent)
    : QAbstractListModel(parent)
    , m_defaultIndex(0)
{
    m_roles.insert(Qt::UserRole, QByteArray("name"));
    m_roles.insert(Qt::UserRole + 1, QByteArray("urlTemplate"));
    m_roles.insert(Qt::UserRole + 2, QByteArray("keyword"));

    connect(&m_network, &QNetworkAccessManager::finished, this, &SearchEngineModel::handleOpenSearchReply);

    load();
    ensureDefaultEngines();
}

void SearchEngineModel::ensureDefaultEngines()
{
    if (!m_engines.isEmpty()) {
        return;
    }

    beginResetModel();
    m_engines.append({ QStringLiteral("DuckDuckGo"), QStringLiteral("https://duckduckgo.com/?q=%s&t=nemomobile&ia=web"), QStringLiteral("ddg") });
    m_engines.append({ QStringLiteral("Google"), QStringLiteral("https://www.google.com/search?q=%s"), QStringLiteral("g") });
    m_engines.append({ QStringLiteral("Bing"), QStringLiteral("https://www.bing.com/search?q=%s"), QStringLiteral("b") });
    m_engines.append({ QStringLiteral("Wikipedia"), QStringLiteral("https://en.wikipedia.org/w/index.php?search=%s"), QStringLiteral("w") });
    m_defaultIndex = 0;
    endResetModel();
    save();
}

void SearchEngineModel::load()
{
    QSettings settings;
    const QByteArray data = settings.value(QStringLiteral("searchEngines")).toByteArray();
    const int defaultIndex = settings.value(QStringLiteral("defaultSearchEngine"), 0).toInt();

    if (data.isEmpty()) {
        m_defaultIndex = 0;
        return;
    }

    const QJsonDocument doc = QJsonDocument::fromJson(data);
    if (!doc.isArray()) {
        m_defaultIndex = 0;
        return;
    }

    beginResetModel();
    m_engines.clear();
    const QJsonArray array = doc.array();
    for (const QJsonValue& value : array) {
        const QJsonObject obj = value.toObject();
        const QString name = obj.value(QStringLiteral("name")).toString().trimmed();
        const QString urlTemplate = obj.value(QStringLiteral("urlTemplate")).toString().trimmed();
        const QString keyword = obj.value(QStringLiteral("keyword")).toString().trimmed();
        if (name.isEmpty() || urlTemplate.isEmpty() || !urlTemplate.contains(QStringLiteral("%s"))) {
            continue;
        }
        m_engines.append({ name, urlTemplate, keyword });
    }
    m_defaultIndex = qBound(0, defaultIndex, qMax(0, m_engines.count() - 1));
    endResetModel();
}

void SearchEngineModel::save() const
{
    QJsonArray array;
    for (const SearchEngine& engine : m_engines) {
        QJsonObject obj;
        obj.insert(QStringLiteral("name"), engine.name);
        obj.insert(QStringLiteral("urlTemplate"), engine.urlTemplate);
        obj.insert(QStringLiteral("keyword"), engine.keyword);
        array.append(obj);
    }

    QSettings settings;
    settings.setValue(QStringLiteral("searchEngines"), QJsonDocument(array).toJson(QJsonDocument::Compact));
    settings.setValue(QStringLiteral("defaultSearchEngine"), m_defaultIndex);
}

QVariant SearchEngineModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_engines.count()) {
        return QVariant();
    }

    const SearchEngine& engine = m_engines.at(index.row());
    switch (role) {
    case Qt::UserRole:
        return engine.name;
    case Qt::UserRole + 1:
        return engine.urlTemplate;
    case Qt::UserRole + 2:
        return engine.keyword;
    default:
        return QVariant();
    }
}

int SearchEngineModel::rowCount(const QModelIndex& parent) const
{
    if (parent.isValid()) {
        return 0;
    }
    return m_engines.count();
}

void SearchEngineModel::addEngine(const QString& name, const QString& urlTemplate, const QString& keyword)
{
    const QString trimmedName = name.trimmed();
    const QString trimmedUrl = urlTemplate.trimmed();
    if (trimmedName.isEmpty() || trimmedUrl.isEmpty() || !trimmedUrl.contains(QStringLiteral("%s"))) {
        return;
    }

    const int newIndex = m_engines.count();
    beginInsertRows(QModelIndex(), newIndex, newIndex);
    m_engines.append({ trimmedName, trimmedUrl, keyword.trimmed() });
    endInsertRows();
    save();
}

bool SearchEngineModel::addEngineFromOpenSearch(const QString& xml)
{
    QXmlStreamReader reader(xml);
    QString name;
    QString urlTemplate;

    while (!reader.atEnd()) {
        reader.readNext();
        if (!reader.isStartElement()) {
            continue;
        }

        if (reader.name() == QLatin1String("ShortName")) {
            name = reader.readElementText().trimmed();
        } else if (reader.name() == QLatin1String("Url")) {
            const QXmlStreamAttributes attrs = reader.attributes();
            const QString type = attrs.value(QLatin1String("type")).toString();
            if (type.isEmpty() || type == QLatin1String("text/html")) {
                QString tmpl = attrs.value(QLatin1String("template")).toString().trimmed();
                if (!tmpl.isEmpty()) {
                    tmpl.replace(QLatin1String("{searchTerms}"), QLatin1String("%s"));
                    tmpl.replace(QLatin1String("{searchTerms?}"), QLatin1String("%s"));
                    if (tmpl.contains(QLatin1String("%s"))) {
                        urlTemplate = tmpl;
                    }
                }
            }
        }
    }

    if (reader.hasError() || name.isEmpty() || urlTemplate.isEmpty()) {
        return false;
    }

    addEngine(name, urlTemplate);
    return true;
}

void SearchEngineModel::addEngineFromOpenSearchUrl(const QString& url)
{
    const QUrl qurl(url);
    if (!qurl.isValid()) {
        emit openSearchImportFinished(false, QString());
        return;
    }

    QNetworkRequest request(qurl);
    request.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("GlacierBrowser/1.0"));
    m_network.get(request);
}

void SearchEngineModel::handleOpenSearchReply(QNetworkReply* reply)
{
    if (!reply) {
        return;
    }

    reply->deleteLater();

    if (reply->error() != QNetworkReply::NoError) {
        emit openSearchImportFinished(false, QString());
        return;
    }

    const QByteArray xml = reply->readAll();
    const bool ok = addEngineFromOpenSearch(QString::fromUtf8(xml));
    QString importedName;
    if (ok && !m_engines.isEmpty()) {
        importedName = m_engines.last().name;
    }
    emit openSearchImportFinished(ok, importedName);
}

void SearchEngineModel::removeEngine(int index)
{
    if (index < 0 || index >= m_engines.count() || m_engines.count() <= 1) {
        return;
    }

    beginRemoveRows(QModelIndex(), index, index);
    m_engines.removeAt(index);
    endRemoveRows();

    if (m_defaultIndex >= m_engines.count()) {
        m_defaultIndex = m_engines.count() - 1;
    } else if (m_defaultIndex > index) {
        m_defaultIndex -= 1;
    } else if (m_defaultIndex == index) {
        m_defaultIndex = 0;
    }
    emit defaultIndexChanged(m_defaultIndex);
    save();
}

void SearchEngineModel::updateEngine(int index, const QString& name, const QString& urlTemplate, const QString& keyword)
{
    if (index < 0 || index >= m_engines.count()) {
        return;
    }
    const QString trimmedName = name.trimmed();
    const QString trimmedUrl = urlTemplate.trimmed();
    if (trimmedName.isEmpty() || trimmedUrl.isEmpty() || !trimmedUrl.contains(QStringLiteral("%s"))) {
        return;
    }
    SearchEngine& engine = m_engines[index];
    engine.name = trimmedName;
    engine.urlTemplate = trimmedUrl;
    engine.keyword = keyword.trimmed();
    const QModelIndex idx = createIndex(index, 0);
    emit dataChanged(idx, idx);
    save();
}

void SearchEngineModel::moveEngine(int from, int to)
{
    if (from < 0 || from >= m_engines.count() || to < 0 || to >= m_engines.count() || from == to) {
        return;
    }
    const int dest = to > from ? to + 1 : to;
    beginMoveRows(QModelIndex(), from, from, QModelIndex(), dest);
    m_engines.move(from, to);
    endMoveRows();

    if (m_defaultIndex == from) {
        m_defaultIndex = to;
    } else if (from < m_defaultIndex && to >= m_defaultIndex) {
        m_defaultIndex -= 1;
    } else if (from > m_defaultIndex && to <= m_defaultIndex) {
        m_defaultIndex += 1;
    }
    emit defaultIndexChanged(m_defaultIndex);
    save();
}

void SearchEngineModel::setDefaultIndex(int index)
{
    if (index < 0 || index >= m_engines.count() || index == m_defaultIndex) {
        return;
    }
    m_defaultIndex = index;
    emit defaultIndexChanged(m_defaultIndex);
    save();
}

QString SearchEngineModel::searchUrl(const QString& query) const
{
    if (m_engines.isEmpty()) {
        return QStringLiteral("https://duckduckgo.com/?q=%1").arg(QString::fromUtf8(QUrl::toPercentEncoding(query)));
    }

    const SearchEngine& engine = m_engines.at(qBound(0, m_defaultIndex, m_engines.count() - 1));
    QString url = engine.urlTemplate;
    url.replace(QStringLiteral("%s"), QString::fromUtf8(QUrl::toPercentEncoding(query)));
    return url;
}

QString SearchEngineModel::resolveInput(const QString& input) const
{
    const QString value = input.trimmed();
    if (value.isEmpty()) {
        return QString();
    }

    const int space = value.indexOf(QLatin1Char(' '));
    if (space > 0) {
        const QString prefix = value.left(space).toLower();
        const QString query = value.mid(space + 1).trimmed();
        if (!query.isEmpty()) {
            for (const SearchEngine& engine : m_engines) {
                if (engine.keyword.toLower() == prefix) {
                    QString url = engine.urlTemplate;
                    url.replace(QStringLiteral("%s"), QString::fromUtf8(QUrl::toPercentEncoding(query)));
                    return url;
                }
            }
        }
    }

    return searchUrl(value);
}

QString SearchEngineModel::defaultSearchUrl() const
{
    if (m_engines.isEmpty()) {
        return QStringLiteral("https://duckduckgo.com/?q=%s&t=nemomobile&ia=web");
    }
    return m_engines.at(qBound(0, m_defaultIndex, m_engines.count() - 1)).urlTemplate;
}

QString SearchEngineModel::defaultHomeUrl() const
{
    if (m_engines.isEmpty()) {
        return QStringLiteral("https://duckduckgo.com");
    }
    const QString tpl = m_engines.at(qBound(0, m_defaultIndex, m_engines.count() - 1)).urlTemplate;
    const QUrl url(tpl);
    if (url.isValid() && !url.scheme().isEmpty() && !url.host().isEmpty()) {
        QUrl home;
        home.setScheme(url.scheme());
        home.setHost(url.host());
        home.setPort(url.port());
        return home.toString();
    }
    return QStringLiteral("https://duckduckgo.com");
}
