#include <QProcess>
#include <QTemporaryDir>
#include <QtTest>

#include "PlatformFactory.h"
#include "common/HostsNetworkBlocker.h"
#ifdef Q_OS_LINUX
#include "linux/LinuxProcessController.h"
#endif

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

#ifdef Q_OS_LINUX
    void cgroupAppIds()
    {
        const QString base = "0::/user.slice/user-1000.slice/user@1000.service/app.slice/";
        QCOMPARE(LinuxProcessController::appIdFromCgroup(base + "app-gnome-org.gnome.Maps-1234.scope"),
                 QString("org.gnome.Maps"));
        QCOMPARE(LinuxProcessController::appIdFromCgroup(base + "app-gnome-libreoffice\\x2dwriter-77.scope"),
                 QString("libreoffice-writer"));
        QCOMPARE(LinuxProcessController::appIdFromCgroup(base + "app-com.google.Chrome-4255.scope"),
                 QString("com.google.Chrome"));
        QCOMPARE(LinuxProcessController::appIdFromCgroup(base + "dbus-:1.2-org.gnome.TextEditor@0.service"),
                 QString("org.gnome.TextEditor"));
        QCOMPARE(LinuxProcessController::appIdFromCgroup(base + "app-flatpak-com.spotify.Client-991.scope"),
                 QString("com.spotify.Client"));
        // не програми
        QVERIFY(LinuxProcessController::appIdFromCgroup(base + "vte-spawn-abc.scope").isEmpty());
        QVERIFY(LinuxProcessController::appIdFromCgroup("0::/user.slice/user-1000.slice/session-2.scope").isEmpty());
        QVERIFY(LinuxProcessController::appIdFromCgroup(
                    "0::/user.slice/user-1000.slice/user@1000.service/session.slice/org.gnome.Shell@wayland.service")
                    .isEmpty());
        QVERIFY(LinuxProcessController::appIdFromCgroup("").isEmpty());
    }
#endif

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
