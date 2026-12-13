#include "AppCatalog.h"

#include <QDir>
#include <QDirIterator>
#include <QFileIconProvider>
#include <QFileInfo>
#include <QSet>
#include <QSettings>
#include <QStandardPaths>

#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <tlhelp32.h>
#endif

namespace {

bool isNoise(const QString &name)
{
    const QString n = name.toLower();
    return n.contains("uninstall") || n.startsWith("unins") || n.contains("readme") || n.contains("help")
           || n.contains("update") || n.contains("setup");
}

QList<AppInfo> enumerateRunning()
{
    QList<AppInfo> result;
    QSet<QString> seen;
#ifdef Q_OS_WIN
    const QString windowsDir = QDir::fromNativeSeparators(qEnvironmentVariable("SystemRoot", "C:/Windows")).toLower();
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE)
        return result;
    PROCESSENTRY32W entry;
    entry.dwSize = sizeof(entry);
    if (Process32FirstW(snap, &entry)) {
        do {
            const QString exe = QString::fromWCharArray(entry.szExeFile);
            if (seen.contains(exe.toLower()))
                continue;
            HANDLE process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, entry.th32ProcessID);
            if (!process)
                continue;  // чужі або системні процеси — пропускаємо
            wchar_t buffer[1024];
            DWORD size = 1024;
            QString path;
            if (QueryFullProcessImageNameW(process, 0, buffer, &size))
                path = QDir::fromNativeSeparators(QString::fromWCharArray(buffer, int(size)));
            CloseHandle(process);
            if (path.isEmpty() || path.toLower().startsWith(windowsDir))
                continue;
            seen.insert(exe.toLower());
            result << AppInfo{ exe, AppCatalog::baseName(exe), path };
        } while (Process32NextW(snap, &entry));
    }
    CloseHandle(snap);
#else
    const QStringList pids = QDir("/proc").entryList(QDir::Dirs | QDir::NoDotAndDotDot);
    for (const QString &pid : pids) {
        bool numeric = false;
        pid.toInt(&numeric);
        if (!numeric)
            continue;
        const QString path = QFileInfo("/proc/" + pid + "/exe").symLinkTarget();
        if (path.isEmpty())
            continue;
        const QString exe = QFileInfo(path).fileName();
        if (seen.contains(exe.toLower()))
            continue;
        seen.insert(exe.toLower());
        result << AppInfo{ exe, AppCatalog::baseName(exe), "theme:" + exe.toLower() };
    }
#endif
    std::sort(result.begin(), result.end(),
              [](const AppInfo &a, const AppInfo &b) { return a.name.compare(b.name, Qt::CaseInsensitive) < 0; });
    return result;
}

} // namespace

AppCatalog &AppCatalog::instance()
{
    static AppCatalog catalog;
    return catalog;
}

QString AppCatalog::baseName(const QString &exe)
{
    QString n = exe;
    if (n.endsWith(".exe", Qt::CaseInsensitive))
        n.chop(4);
    return n;
}

QString AppCatalog::processIdForExec(const QString &exec, const QString &desktopId)
{
    // слова Exec= з урахуванням лапок
    QStringList args;
    QString word;
    bool quoted = false;
    bool hasWord = false;
    for (const QChar c : exec) {
        if (c == '"') {
            quoted = !quoted;
            hasWord = true;
        } else if (c.isSpace() && !quoted) {
            if (hasWord)
                args << word;
            word.clear();
            hasWord = false;
        } else {
            word += c;
            hasWord = true;
        }
    }
    if (hasWord)
        args << word;

    // «env VAR=1 program …»
    while (!args.isEmpty()
           && (QFileInfo(args.first()).fileName() == "env" || (args.first().contains('=') && !args.first().startsWith('/'))))
        args.removeFirst();
    if (args.isEmpty())
        return {};

    const QString program = args.first();
    const QString base = QFileInfo(program).fileName();
    const QString fallback = desktopId.isEmpty() ? base : desktopId;

    // shell-обгортки, які запускають бінарник з іншою назвою
    static const QHash<QString, QString> wrappers = {
        { "google-chrome", "chrome" },       { "google-chrome-stable", "chrome" },
        { "google-chrome-beta", "chrome" },  { "google-chrome-unstable", "chrome" },
        { "brave-browser", "brave" },        { "brave-browser-stable", "brave" },
        { "microsoft-edge", "msedge" },      { "microsoft-edge-stable", "msedge" },
        { "vivaldi", "vivaldi-bin" },        { "vivaldi-stable", "vivaldi-bin" },
        { "libreoffice", "soffice.bin" },    { "soffice", "soffice.bin" },
        { "lowriter", "soffice.bin" },       { "localc", "soffice.bin" },
        { "loimpress", "soffice.bin" },      { "lodraw", "soffice.bin" },
    };
    if (const auto it = wrappers.constFind(base); it != wrappers.cend())
        return it.value();

    // запускачі та інтерпретатори: процес програми зветься інакше
    static const QSet<QString> launchers = { "gapplication", "flatpak", "gtk-launch", "dbus-send", "sh",
                                             "bash", "python", "python3", "gjs", "node", "java", "perl" };
    if (launchers.contains(base))
        return fallback;

    // скрипт на gjs/python: процес — це інтерпретатор, шукаємо за cgroup
    const QString path = program.startsWith('/') ? program : QStandardPaths::findExecutable(program);
    QFile file(path);
    if (!path.isEmpty() && file.open(QIODevice::ReadOnly)) {
        const QByteArray head = file.read(256);
        if (head.startsWith("#!")) {
            QStringList shebang = QString::fromUtf8(head.mid(2, head.indexOf('\n') - 2)).split(' ', Qt::SkipEmptyParts);
            if (!shebang.isEmpty() && QFileInfo(shebang.first()).fileName() == "env")
                shebang.removeFirst();
            while (!shebang.isEmpty() && shebang.first().startsWith('-'))
                shebang.removeFirst();
            static const QSet<QString> shells = { "sh", "bash", "dash", "zsh", "ksh" };
            // shell-скрипт зазвичай запускає однойменний бінарник (firefox, thunderbird)
            const QString interpreter = shebang.isEmpty() ? QString() : QFileInfo(shebang.first()).fileName();
            if (!shells.contains(interpreter))
                return fallback;
        }
    }
    return base;
}

QList<AppInfo> AppCatalog::running()
{
    const QDateTime now = QDateTime::currentDateTime();
    if (!m_runningAt.isValid() || m_runningAt.msecsTo(now) > 5000) {
        m_running = enumerateRunning();
        m_runningAt = now;
    }
    return m_running;
}

QList<AppInfo> AppCatalog::installed()
{
    if (!m_indexed)
        buildIndex();
    return m_installed;
}

void AppCatalog::buildIndex()
{
    m_indexed = true;
    QSet<QString> seen;
    QStringList roots = QStandardPaths::standardLocations(QStandardPaths::ApplicationsLocation);
#ifdef Q_OS_WIN
    // Qt повертає лише особисте меню «Пуск»; більшість програм ставить ярлики
    // у спільне меню для всіх користувачів, а дехто — лише на робочий стіл
    const QString programData = QDir::fromNativeSeparators(qEnvironmentVariable("ProgramData", "C:/ProgramData"));
    const QString publicDir = QDir::fromNativeSeparators(qEnvironmentVariable("PUBLIC", "C:/Users/Public"));
    roots << programData + "/Microsoft/Windows/Start Menu/Programs";
    // на робочому столі бувають великі папки — там дивимося лише верхній рівень
    const QStringList flatRoots = { QStandardPaths::writableLocation(QStandardPaths::DesktopLocation),
                                    publicDir + "/Desktop" };
    roots << flatRoots;
#endif
    for (const QString &root : roots) {
#ifdef Q_OS_WIN
        QDirIterator it(root, { "*.lnk" }, QDir::Files,
                        flatRoots.contains(root) ? QDirIterator::NoIteratorFlags : QDirIterator::Subdirectories);
        while (it.hasNext()) {
            const QFileInfo lnk(it.next());
            const QString name = lnk.completeBaseName();
            if (isNoise(name))
                continue;
            const QFileInfo target(lnk.symLinkTarget());
            if (!target.fileName().endsWith(".exe", Qt::CaseInsensitive))
                continue;
            AppInfo info;
            info.name = name;
            // Discord і подібні запускаються через Update.exe — тоді процес зветься як ярлик
            if (target.fileName().compare("Update.exe", Qt::CaseInsensitive) == 0) {
                info.exe = name + ".exe";
                info.iconSource = lnk.absoluteFilePath();
            } else {
                info.exe = target.fileName();
                info.iconSource = target.absoluteFilePath();
            }
            if (seen.contains(info.exe.toLower()))
                continue;
            seen.insert(info.exe.toLower());
            m_installed << info;
        }
#else
        QDirIterator it(root, { "*.desktop" }, QDir::Files, QDirIterator::Subdirectories);
        while (it.hasNext()) {
            QSettings desktop(it.next(), QSettings::IniFormat);
            desktop.beginGroup("Desktop Entry");
            if (desktop.value("NoDisplay").toString() == "true" || desktop.value("Type").toString() != "Application")
                continue;
            // ідентифікатор .desktop: шлях відносно теки меню, «/» → «-»
            QString desktopId = QDir(root).relativeFilePath(it.filePath());
            desktopId.chop(8);  // «.desktop»
            desktopId.replace('/', '-');
            AppInfo info;
            // QSettings розбиває значення з комами на список
            const QVariant execValue = desktop.value("Exec");
            const QString exec = execValue.typeId() == QMetaType::QStringList
                                     ? execValue.toStringList().join(',')
                                     : execValue.toString();
            info.exe = AppCatalog::processIdForExec(exec, desktopId);
            if (info.exe.isEmpty())
                continue;
            info.name = desktop.value("Name").toString();
            // Writer, Calc та Impress — один процес soffice.bin
            if (info.exe == "soffice.bin")
                info.name = "LibreOffice";
            const QString icon = desktop.value("Icon").toString();
            info.iconSource = icon.startsWith('/') ? icon : "theme:" + icon;
            if (info.name.isEmpty() || seen.contains(info.exe.toLower()))
                continue;
            seen.insert(info.exe.toLower());
            m_installed << info;
        }
#endif
    }
    std::sort(m_installed.begin(), m_installed.end(),
              [](const AppInfo &a, const AppInfo &b) { return a.name.compare(b.name, Qt::CaseInsensitive) < 0; });
}

const AppInfo *AppCatalog::find(const QList<AppInfo> &list, const QString &exe, bool byName) const
{
    const QString base = baseName(exe);
    for (const AppInfo &a : list) {
        if (!byName && a.exe.compare(exe, Qt::CaseInsensitive) == 0)
            return &a;
        if (byName && a.name.compare(base, Qt::CaseInsensitive) == 0)
            return &a;
    }
    return nullptr;
}

QIcon AppCatalog::iconFromSource(const QString &source) const
{
    if (source.isEmpty())
        return {};
    if (source.startsWith("theme:"))
        return QIcon::fromTheme(source.mid(6));
    if (!QFileInfo::exists(source))
        return {};
    // картинка (іконки .desktop у Linux) — беремо саму картинку, а не значок файлу
    static const QStringList images = { "png", "svg", "xpm", "ico", "jpg" };
    if (images.contains(QFileInfo(source).suffix().toLower()))
        return QIcon(source);
    static QFileIconProvider provider;
    return provider.icon(QFileInfo(source));
}

QIcon AppCatalog::icon(const QString &exe)
{
    const QString key = exe.toLower();
    if (m_icons.contains(key))
        return m_icons.value(key);

    QIcon icon;
    const QList<AppInfo> live = running();
    const QList<AppInfo> menu = installed();
    if (const AppInfo *a = find(live, exe, false))
        icon = iconFromSource(a->iconSource);
    if (icon.isNull())
        if (const AppInfo *a = find(menu, exe, false))
            icon = iconFromSource(a->iconSource);
    if (icon.isNull())
        if (const AppInfo *a = find(menu, exe, true))
            icon = iconFromSource(a->iconSource);
    if (icon.isNull())
        icon = QIcon::fromTheme(baseName(exe).toLower());

    // запам'ятовуємо лише знайдені: програму можуть запустити пізніше
    if (!icon.isNull())
        m_icons.insert(key, icon);
    return icon;
}

QString AppCatalog::displayName(const QString &exe)
{
    if (const AppInfo *a = find(installed(), exe, false))
        return a->name;
    return baseName(exe);
}
