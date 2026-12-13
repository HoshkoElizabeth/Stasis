#ifndef APPCATALOG_H
#define APPCATALOG_H

#include <QDateTime>
#include <QHash>
#include <QIcon>
#include <QList>
#include <QString>

// програма, яку можна присипляти: назва процесу, зрозуміла назва, звідки брати іконку
struct AppInfo
{
    QString exe;         // «Discord.exe» — саме це зберігається в середовищі
    QString name;        // «Discord»
    QString iconSource;  // шлях до .exe/.lnk або «theme:назва»
};

// знаходить іконки програм за назвою процесу: серед запущених процесів і ярликів меню «Пуск»
class AppCatalog
{
public:
    static AppCatalog &instance();

    QIcon icon(const QString &exe);         // може бути порожньою — тоді малюємо монограму
    QString displayName(const QString &exe);

    QList<AppInfo> running();               // запущені зараз (знімок оновлюється раз на кілька секунд)
    QList<AppInfo> installed();             // з меню «Пуск» / .desktop-файлів

    static QString baseName(const QString &exe);

    // Linux: що зберігати для запису .desktop, щоб служба знайшла процес.
    // Назва бінарника, якщо Exec= запускає його напряму чи через shell-обгортку
    // (google-chrome-stable → chrome); інакше ідентифікатор .desktop, за яким
    // служба шукає процеси в cgroup (gapplication, gjs, python)
    static QString processIdForExec(const QString &exec, const QString &desktopId);

private:
    AppCatalog() = default;
    void buildIndex();
    QIcon iconFromSource(const QString &source) const;
    const AppInfo *find(const QList<AppInfo> &list, const QString &exe, bool byName) const;

    bool m_indexed = false;
    QList<AppInfo> m_installed;
    QList<AppInfo> m_running;
    QDateTime m_runningAt;
    QHash<QString, QIcon> m_icons;
};

#endif // APPCATALOG_H
