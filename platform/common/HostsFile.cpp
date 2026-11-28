#include "HostsFile.h"

namespace HostsFile {

QString removeBlock(const QString &content)
{
    QString normalized = content;
    normalized.replace("\r\n", "\n");

    QStringList result;
    const QStringList lines = normalized.split('\n');
    for (const QString &line : lines) {
        if (!line.contains(kMarker))
            result << line;
    }
    while (!result.isEmpty() && result.last().trimmed().isEmpty())
        result.removeLast();

    return result.isEmpty() ? QString() : result.join('\n') + '\n';
}

QString applyBlock(const QString &content, const QStringList &domains)
{
    QString result = removeBlock(content);

    for (const QString &raw : domains) {
        const QString domain = raw.trimmed().toLower();
        if (domain.isEmpty())
            continue;
        // Блокуємо і домен, і його www-версію, для IPv4 та IPv6
        QStringList variants{ domain };
        if (!domain.startsWith("www."))
            variants << "www." + domain;
        for (const QString &host : variants) {
            result += "0.0.0.0 " + host + " " + kMarker + '\n';
            result += ":: " + host + " " + kMarker + '\n';
        }
    }
    return result;
}

bool hasBlock(const QString &content)
{
    return content.contains(kMarker);
}

} // namespace HostsFile
