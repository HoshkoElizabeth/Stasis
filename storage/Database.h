#ifndef DATABASE_H
#define DATABASE_H

#include <QSqlDatabase>
#include <QString>

class Database
{
public:
    // ":memory:" для тестів
    explicit Database(const QString &path, const QString &connectionName = "stasis");
    ~Database();

    bool open();
    QSqlDatabase connection() const;
    QString lastError() const { return m_lastError; }

    static QString defaultPath();

private:
    bool createSchema();

    QString m_path;
    QString m_connectionName;
    QString m_lastError;
};

#endif // DATABASE_H
