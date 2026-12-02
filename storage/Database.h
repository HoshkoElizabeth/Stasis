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
    static constexpr int kSchemaVersion = 2;

private:
    bool createSchema();
    bool migrate();

    QString m_path;
    QString m_connectionName;
    QString m_lastError;
};

#endif // DATABASE_H
