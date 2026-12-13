#include "LinuxProcessController.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>

#include <unistd.h>

namespace {

QString readFirstLine(const QString &path)
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly))
        return {};
    return QString::fromUtf8(f.readLine()).trimmed();
}

// systemd екранує «-» та інші символи в назвах юнітів як \x2d
QString unescapeUnit(const QString &s)
{
    QString out;
    for (qsizetype i = 0; i < s.size(); ++i) {
        if (s[i] == '\\' && i + 3 < s.size() && s[i + 1] == 'x') {
            bool ok = false;
            const int code = s.mid(i + 2, 2).toInt(&ok, 16);
            if (ok) {
                out += QChar(code);
                i += 3;
                continue;
            }
        }
        out += s[i];
    }
    return out;
}

} // namespace

QString LinuxProcessController::appIdFromCgroup(const QString &cgroupLine)
{
    // cgroup v2: «0::/user.slice/.../app.slice/app-gnome-org.gnome.Maps-1234.scope»
    if (!cgroupLine.startsWith("0::"))
        return {};
    QString unit = cgroupLine.section('/', -1);

    if (unit.endsWith(".scope"))
        unit.chop(6);
    else if (unit.endsWith(".service"))
        unit.chop(8);
    else
        return {};

    // app-<launcher>-<id>-<random>.scope, app-<launcher>-<id>@<random>.service,
    // dbus-:1.2-<id>@0.service (D-Bus-активовані програми GNOME)
    if (!unit.startsWith("app-") && !unit.startsWith("dbus-"))
        return {};
    const qsizetype at = unit.indexOf('@');
    if (at >= 0)
        unit.truncate(at);
    else if (unit.startsWith("app-"))
        unit = unit.section('-', 0, -2);
    else
        return {};

    const QString id = unescapeUnit(unit.section('-', -1));
    return id == "app" || id == "dbus" ? QString() : id;
}

QList<qint64> LinuxProcessController::findProcesses(const QString &name)
{
    if (name.isEmpty())
        return {};

    // comm обрізається до 15 символів
    const QString wantedComm = name.left(15);
    const qint64 self = getpid();

    QList<qint64> pids;
    const QStringList entries = QDir("/proc").entryList(QDir::Dirs | QDir::NoDotAndDotDot);
    for (const QString &entry : entries) {
        bool isNumber = false;
        const qint64 pid = entry.toLongLong(&isNumber);
        if (!isNumber || pid == self)
            continue;
        const QString dir = "/proc/" + entry;

        // 1) назва потоку; збігається, коли .desktop запускає бінарник напряму
        if (readFirstLine(dir + "/comm") == wantedComm) {
            pids << pid;
            continue;
        }

        // 2) справжній бінарник: різні назви через символьні посилання
        QString exe = QFileInfo(dir + "/exe").symLinkTarget();
        if (!exe.isEmpty()) {
            exe.remove(" (deleted)");
            if (QFileInfo(exe).fileName() == name) {
                pids << pid;
                continue;
            }
        }

        // 3) ідентифікатор програми з cgroup: так знаходяться програми на gjs/python
        //    і всі дочірні процеси програми, запущеної з меню
        const QString appId = appIdFromCgroup(readFirstLine(dir + "/cgroup"));
        if (!appId.isEmpty() && appId.compare(name, Qt::CaseInsensitive) == 0)
            pids << pid;
    }
    return pids;
}
