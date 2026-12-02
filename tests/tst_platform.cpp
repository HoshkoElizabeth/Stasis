#include <QProcess>
#include <QTemporaryDir>
#include <QtTest>

#include "PlatformFactory.h"
#include "common/HostsNetworkBlocker.h"

// справжній адаптер ОС, без заглушок; працює без прав адміністратора
class TestPlatform : public QObject
{
    Q_OBJECT

private:
    class TempHostsBlocker : public HostsNetworkBlocker
    {
    public:
        explicit TempHostsBlocker(const QString &path) : m_path(path) {}

    protected:
        QString hostsPath() const override { return m_path; }
        void flushDnsCache() override {}

    private:
        QString m_path;
    };

    static QString tickerName()
    {
#ifdef Q_OS_WIN
        return "stasis_ticker.exe";
#else
        return "stasis_ticker";
#endif
    }

    static QByteArray readFile(const QString &path)
    {
        QFile f(path);
        if (!f.open(QIODevice::ReadOnly | QIODevice::Text))
            return {};
        return f.readAll();
    }

private slots:
    void platformIsDetected()
    {
        qInfo() << "Platform:" << PlatformFactory::platformName();
        QVERIFY(PlatformFactory::createNetworkBlocker());
        QVERIFY(PlatformFactory::createProcessController());
    }

    void processIsFrozenAndResumed()
    {
        QProcess ticker;
        ticker.start(QCoreApplication::applicationDirPath() + "/" + tickerName());
        QVERIFY2(ticker.waitForStarted(5000), qPrintable(ticker.errorString()));
        QVERIFY(ticker.waitForReadyRead(5000));

        auto controller = PlatformFactory::createProcessController();
        const QList<qint64> pids = controller->findProcesses(tickerName());
        QVERIFY2(pids.contains(ticker.processId()), "ticker was not found by name");

        QVERIFY(controller->suspend(ticker.processId()));
        QTest::qWait(300);
        ticker.readAll();  // те, що встигло надрукуватись до зупинки

        // заморожений процес нічого не друкує
        QVERIFY(!ticker.waitForReadyRead(700));
        QVERIFY(ticker.readAll().isEmpty());

        QVERIFY(controller->resume(ticker.processId()));
        QVERIFY(ticker.waitForReadyRead(3000));

        ticker.kill();
        ticker.waitForFinished(3000);
    }

    void hostsFileRoundTrip()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath("hosts");
        const QByteArray original = "# test hosts\n127.0.0.1 localhost\n";
        {
            QFile f(path);
            QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Text));
            f.write(original);
        }

        TempHostsBlocker blocker(path);
        QVERIFY2(blocker.block({ "youtube.com" }), qPrintable(blocker.lastError()));
        QVERIFY(readFile(path).contains("0.0.0.0 youtube.com # Stasis"));

        QVERIFY(blocker.unblockAll());
        QCOMPARE(readFile(path), original);
    }
};

QTEST_GUILESS_MAIN(TestPlatform)
#include "tst_platform.moc"
