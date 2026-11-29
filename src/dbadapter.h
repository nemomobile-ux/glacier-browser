#ifndef DBADAPTER_H
#define DBADAPTER_H

#include <QMutex>
#include <QObject>
#include <QSqlDatabase>

class DbAdapter : public QObject {
    Q_OBJECT
public:
    static DbAdapter& instance();
    QSqlDatabase& database();

    ~DbAdapter() override;

private:
    explicit DbAdapter(QObject* parent = nullptr);
    Q_DISABLE_COPY(DbAdapter)

    void initDB();

    QSqlDatabase m_db;
    QMutex m_lock;
};

#endif // DBADAPTER_H
