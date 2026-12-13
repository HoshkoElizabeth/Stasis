#include "HostsFile.h"

#include <QHash>
#include <QSet>

namespace HostsFile {

namespace {

// інші адреси того самого сервісу: hosts не знає масок, тож перелічуємо явно
const QHash<QString, QStringList> &relatedDomains()
{
    static const QHash<QString, QStringList> table = {
        { "youtube.com", { "youtu.be", "music.youtube.com", "youtube-nocookie.com", "www.youtube-nocookie.com" } },
        { "facebook.com", { "fb.com", "web.facebook.com" } },
        { "instagram.com", { "instagr.am" } },
        { "twitter.com", { "x.com", "www.x.com", "mobile.twitter.com", "mobile.x.com" } },
        { "x.com", { "twitter.com", "www.twitter.com", "mobile.twitter.com", "mobile.x.com" } },
        { "reddit.com", { "old.reddit.com", "new.reddit.com", "redd.it" } },
        { "tiktok.com", { "vm.tiktok.com", "vt.tiktok.com" } },
        { "twitch.tv", { "m.twitch.tv" } },
    };
    return table;
}

} // namespace

QStringList hostsFor(const QString &domain)
{
    const QString bare = domain.startsWith("www.") ? domain.mid(4) : domain;
    QStringList hosts{ domain };
    auto add = [&hosts](const QString &host) {
        if (!hosts.contains(host))
            hosts << host;
    };
    add(bare);
    add("www." + bare);
    // мобільна версія: m.youtube.com, m.facebook.com
    if (!bare.startsWith("m."))
        add("m." + bare);
    for (const QString &host : relatedDomains().value(bare))
        add(host);
    return hosts;
}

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

    // twitter.com і x.com дають ті самі адреси — пишемо кожну раз
    QSet<QString> written;
    for (const QString &raw : domains) {
        const QString domain = raw.trimmed().toLower();
        if (domain.isEmpty())
            continue;
        for (const QString &host : hostsFor(domain)) {
            if (written.contains(host))
                continue;
            written.insert(host);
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

bool isBlocked(const QString &content, const QStringList &domains)
{
    QString normalized = content;
    normalized.replace("\r\n", "\n");
    for (const QString &raw : domains) {
        const QString domain = raw.trimmed().toLower();
        if (!domain.isEmpty() && !normalized.contains("0.0.0.0 " + domain + " " + kMarker + '\n'))
            return false;
    }
    return true;
}

} // namespace HostsFile
