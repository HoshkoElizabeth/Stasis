#include "WindowsNetworkBlocker.h"

#include <QDir>
#include <QProcess>
#include <QProcessEnvironment>
#include <QSet>
#include <QtEndian>

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <winsock2.h>
#include <windows.h>
#include <iphlpapi.h>
#include <tlhelp32.h>

namespace {

const char *const kQuicRule = "name=Stasis QUIC";

// без вікна консолі й без виводу в журнал служби
void runQuiet(const QString &program, const QStringList &args)
{
    QProcess process;
    process.setStandardOutputFile(QProcess::nullDevice());
    process.setStandardErrorFile(QProcess::nullDevice());
    process.start(program, args);
    process.waitForFinished(10000);
}

QSet<DWORD> browserPids()
{
    static const QStringList names = {
        "chrome.exe", "msedge.exe", "firefox.exe", "brave.exe",
        "opera.exe", "vivaldi.exe", "browser.exe", "arc.exe"
    };

    QSet<DWORD> pids;
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE)
        return pids;

    PROCESSENTRY32W entry;
    entry.dwSize = sizeof(entry);
    if (Process32FirstW(snap, &entry)) {
        do {
            if (names.contains(QString::fromWCharArray(entry.szExeFile), Qt::CaseInsensitive))
                pids.insert(entry.th32ProcessID);
        } while (Process32NextW(snap, &entry));
    }
    CloseHandle(snap);
    return pids;
}

} // namespace

QString WindowsNetworkBlocker::hostsPath() const
{
    // Windows може стояти не на C:
    const QString systemRoot =
        QProcessEnvironment::systemEnvironment().value("SystemRoot", "C:/Windows");
    return QDir::fromNativeSeparators(systemRoot) + "/System32/drivers/etc/hosts";
}

void WindowsNetworkBlocker::flushDnsCache()
{
    runQuiet("ipconfig", { "/flushdns" });
}

// Закриваємо відкриті HTTP/HTTPS з'єднання браузерів, щоб вони
// перепідключилися й наткнулися на hosts. Решту програм не чіпаємо.
// Обмеження: Windows дозволяє так закривати лише IPv4-з'єднання.
void WindowsNetworkBlocker::dropBrowserConnections()
{
    const QSet<DWORD> pids = browserPids();
    if (pids.isEmpty())
        return;

    QByteArray buffer;
    ULONG size = 0;
    DWORD result = ERROR_INSUFFICIENT_BUFFER;
    for (int attempt = 0; attempt < 3 && result == ERROR_INSUFFICIENT_BUFFER; ++attempt) {
        buffer.resize(int(size));
        result = GetExtendedTcpTable(size ? buffer.data() : nullptr, &size, FALSE, AF_INET,
                                     TCP_TABLE_OWNER_PID_CONNECTIONS, 0);
    }
    if (result != NO_ERROR)
        return;

    const auto *table = reinterpret_cast<const MIB_TCPTABLE_OWNER_PID *>(buffer.constData());
    for (DWORD i = 0; i < table->dwNumEntries; ++i) {
        const MIB_TCPROW_OWNER_PID &conn = table->table[i];
        const quint16 port = qFromBigEndian<quint16>(quint16(conn.dwRemotePort));
        if (conn.dwState != MIB_TCP_STATE_ESTAB || (port != 443 && port != 80)
            || !pids.contains(conn.dwOwningPid))
            continue;

        MIB_TCPROW row{};
        row.dwState = MIB_TCP_STATE_DELETE_TCB;
        row.dwLocalAddr = conn.dwLocalAddr;
        row.dwLocalPort = conn.dwLocalPort;
        row.dwRemoteAddr = conn.dwRemoteAddr;
        row.dwRemotePort = conn.dwRemotePort;
        SetTcpEntry(&row);
    }
}

// Chrome часто ходить на YouTube через QUIC, який hosts не зупиняє після
// першого підключення. Поки сесія триває, забороняємо вихідний UDP 443 —
// браузер сам переходить на звичайний HTTPS, а той уже блокується.
void WindowsNetworkBlocker::setQuicBlocked(bool blocked)
{
    runQuiet("netsh", { "advfirewall", "firewall", "delete", "rule", kQuicRule });
    if (blocked)
        runQuiet("netsh", { "advfirewall", "firewall", "add", "rule", kQuicRule,
                            "dir=out", "action=block", "protocol=UDP", "remoteport=443" });
}
