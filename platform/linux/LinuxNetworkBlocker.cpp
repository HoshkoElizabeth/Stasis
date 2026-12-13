#include "LinuxNetworkBlocker.h"

#include <QProcess>
#include <QRegularExpression>
#include <QStandardPaths>

namespace {

QString run(const QString &program, const QStringList &args, int *exitCode = nullptr)
{
    QProcess process;
    process.setStandardErrorFile(QProcess::nullDevice());
    process.start(program, args);
    process.waitForFinished(10000);
    if (exitCode)
        *exitCode = process.exitStatus() == QProcess::NormalExit ? process.exitCode() : -1;
    return QString::fromUtf8(process.readAllStandardOutput());
}

bool hasTool(const QString &name)
{
    return !QStandardPaths::findExecutable(name).isEmpty()
        || !QStandardPaths::findExecutable(name, { "/usr/sbin", "/sbin" }).isEmpty();
}

bool isBrowser(const QString &process)
{
    static const QStringList names = {
        "chrome", "chromium", "chromium-browse", "brave", "msedge", "opera", "vivaldi-bin",
        "firefox", "firefox-bin", "Socket Process", "librewolf"
    };
    return names.contains(process, Qt::CaseInsensitive);
}

const char *const kQuicComment = "stasis-quic";

} // namespace

QString LinuxNetworkBlocker::hostsPath() const
{
    return QStringLiteral("/etc/hosts");
}

void LinuxNetworkBlocker::flushDnsCache()
{
    // без systemd-resolved кешу зазвичай немає
    if (hasTool("resolvectl"))
        run("resolvectl", { "flush-caches" });
}

// Закриваємо відкриті HTTP/HTTPS з'єднання браузерів, щоб після
// перепідключення вони пішли через оновлений hosts. Потрібне ядро
// з CONFIG_INET_DIAG_DESTROY (стандартні ядра Ubuntu/Fedora його мають).
void LinuxNetworkBlocker::dropBrowserConnections()
{
    if (!hasTool("ss"))
        return;

    const QString out = run("ss", { "-tnpH", "state", "established",
                                    "( dport = :443 or dport = :80 )" });
    // "0 0 192.168.1.5:51234 142.250.1.1:443 users:(("chrome",pid=10,fd=3))"
    static const QRegularExpression line(
        R"(^\s*\d+\s+\d+\s+(\S+):(\d+)\s+(\S+):(\d+)\s+users:\(\("([^"]+)\")");

    for (const QString &row : out.split('\n', Qt::SkipEmptyParts)) {
        const auto m = line.match(row);
        if (!m.hasMatch() || !isBrowser(m.captured(5)))
            continue;
        QString src = m.captured(1), dst = m.captured(3);
        src.remove('[').remove(']');
        dst.remove('[').remove(']');
        run("ss", { "-K", "dst", dst, "dport", "=", ":" + m.captured(4),
                    "src", src, "sport", "=", ":" + m.captured(2) });
    }
}

// Поки сесія триває, відхиляємо вихідний UDP 443 (QUIC): браузер
// одразу переходить на звичайний HTTPS, а той уже блокується через hosts.
// Fedora й інші нові дистрибутиви працюють на nftables (часто без iptables),
// тож спершу пробуємо nft з окремою таблицею, яку легко прибрати цілком.
void LinuxNetworkBlocker::setQuicBlocked(bool blocked)
{
    if (hasTool("nft")) {
        int code = 0;
        run("nft", { "delete", "table", "inet", "stasis" }, &code);  // помилка, якщо таблиці нема, — це нормально
        if (blocked) {
            QProcess nft;
            nft.setStandardOutputFile(QProcess::nullDevice());
            nft.setStandardErrorFile(QProcess::nullDevice());
            nft.start("nft", { "-f", "-" });
            nft.write("table inet stasis {\n"
                      "  chain quic {\n"
                      "    type filter hook output priority 0; policy accept;\n"
                      "    udp dport 443 reject\n"
                      "  }\n"
                      "}\n");
            nft.closeWriteChannel();
            nft.waitForFinished(10000);
            if (nft.exitStatus() == QProcess::NormalExit && nft.exitCode() == 0)
                return;
        }
        // при знятті блокування ще й прибираємо можливі старі правила iptables нижче
    }

    for (const QString tool : { QStringLiteral("iptables"), QStringLiteral("ip6tables") }) {
        if (!hasTool(tool))
            continue;
        const QStringList rule = { "OUTPUT", "-p", "udp", "--dport", "443",
                                   "-m", "comment", "--comment", kQuicComment, "-j", "REJECT" };
        // прибираємо всі наші копії правила, скільки б їх не було
        int code = 0;
        for (int i = 0; i < 16; ++i) {
            run(tool, QStringList{ "-D" } + rule, &code);
            if (code != 0)
                break;
        }
        if (blocked)
            run(tool, QStringList{ "-I" } + rule);
    }
}
