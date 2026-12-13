#include <QtTest>

#include "common/HostsFile.h"

class TestHostsFile : public QObject
{
    Q_OBJECT

private:
    const QString original = "# Copyright Microsoft\n127.0.0.1 localhost\n";

private slots:
    void applyAddsBothVariants()
    {
        const QString result = HostsFile::applyBlock(original, { "youtube.com" });
        QVERIFY(result.startsWith(original));
        QVERIFY(result.contains("0.0.0.0 youtube.com # Stasis"));
        QVERIFY(result.contains("0.0.0.0 www.youtube.com # Stasis"));
        QVERIFY(result.contains(":: youtube.com # Stasis"));
    }

    void removeRestoresOriginal()
    {
        const QString blocked = HostsFile::applyBlock(original, { "youtube.com", "tiktok.com" });
        QCOMPARE(HostsFile::removeBlock(blocked), original);
    }

    void applyTwiceDoesNotDuplicate()
    {
        const QString once = HostsFile::applyBlock(original, { "youtube.com" });
        const QString twice = HostsFile::applyBlock(once, { "youtube.com" });
        QCOMPARE(twice, once);
    }

    void userLinesAreNeverTouched()
    {
        const QString withUserLine = original + "10.0.0.5 myserver.local\n";
        const QString blocked = HostsFile::applyBlock(withUserLine, { "youtube.com" });
        QCOMPARE(HostsFile::removeBlock(blocked), withUserLine);
    }

    void handlesWindowsLineEndings()
    {
        const QString crlf = "127.0.0.1 localhost\r\n0.0.0.0 x.com # Stasis\r\n";
        QCOMPARE(HostsFile::removeBlock(crlf), QString("127.0.0.1 localhost\n"));
    }

    void isBlockedDetectsTampering()
    {
        const QString blocked = HostsFile::applyBlock(original, { "youtube.com", "tiktok.com" });
        QVERIFY(HostsFile::isBlocked(blocked, { "youtube.com", "tiktok.com" }));
        QString edited = blocked;
        edited.remove("0.0.0.0 tiktok.com # Stasis\n");
        QVERIFY(!HostsFile::isBlocked(edited, { "youtube.com", "tiktok.com" }));
    }

    void youtubeAliasesAreBlocked()
    {
        const QStringList hosts = HostsFile::hostsFor("youtube.com");
        for (const char *h : { "youtube.com", "www.youtube.com", "m.youtube.com", "youtu.be", "music.youtube.com" })
            QVERIFY2(hosts.contains(h), h);
    }

    void wwwInputIsNormalized()
    {
        const QStringList hosts = HostsFile::hostsFor("www.reddit.com");
        QVERIFY(hosts.contains("reddit.com"));
        QVERIFY(hosts.contains("m.reddit.com"));
        QVERIFY(hosts.contains("old.reddit.com"));
        QCOMPARE(hosts.count("www.reddit.com"), 1);
    }

    void overlappingDomainsAreWrittenOnce()
    {
        const QString result = HostsFile::applyBlock(original, { "twitter.com", "x.com" });
        QCOMPARE(result.count("0.0.0.0 x.com # Stasis\n"), 1);
        QCOMPARE(result.count("0.0.0.0 twitter.com # Stasis\n"), 1);
        QCOMPARE(HostsFile::removeBlock(result), original);
    }

    void hasBlockDetectsLeftovers()
    {
        QVERIFY(!HostsFile::hasBlock(original));
        QVERIFY(HostsFile::hasBlock(HostsFile::applyBlock(original, { "a.com" })));
    }
};

QTEST_GUILESS_MAIN(TestHostsFile)
#include "tst_hostsfile.moc"
