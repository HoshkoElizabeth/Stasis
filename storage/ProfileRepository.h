#ifndef PROFILEREPOSITORY_H
#define PROFILEREPOSITORY_H

#include <QList>
#include <QSqlDatabase>
#include <optional>

#include "model/Profile.h"

class ProfileRepository
{
public:
    explicit ProfileRepository(QSqlDatabase db);

    QList<Profile> all() const;
    std::optional<Profile> find(int id) const;

    // id == -1 → новий профіль; повертає id або -1
    int save(const Profile &profile);
    bool remove(int id);

    bool isEmpty() const;
    QString lastError() const { return m_lastError; }

private:
    QStringList loadList(const QString &table, const QString &column, int profileId) const;
    bool replaceList(const QString &table, const QString &column, int profileId,
                     const QStringList &values);

    QSqlDatabase m_db;
    QString m_lastError;
};

#endif // PROFILEREPOSITORY_H
