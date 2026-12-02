#include "MainWindow.h"

#include <QJsonArray>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>
#include <QWidget>

#include "ServiceClient.h"
#include "widgets/ActivityHeatmap.h"
#include "launcher/ServiceLauncher.h"
#include "protocol/Protocol.h"

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_client(new ServiceClient(Protocol::kServerName, this))
{
    setWindowTitle("Stasis");
    resize(900, 420);

    auto *central = new QWidget(this);
    auto *layout = new QVBoxLayout(central);

    auto *title = new QLabel("Stasis", central);
    title->setStyleSheet("font-size: 24px; font-weight: 600;");
    m_status = new QLabel(central);
    m_start = new QPushButton(tr("Запустити службу"), central);
    m_summary = new QLabel(central);
    m_heatmap = new ActivityHeatmap(central);

    layout->addWidget(title);
    layout->addWidget(m_status);
    layout->addWidget(m_start);
    layout->addSpacing(12);
    layout->addWidget(m_summary);
    layout->addWidget(m_heatmap);
    layout->addStretch();
    setCentralWidget(central);

    connect(m_start, &QPushButton::clicked, this, &MainWindow::startService);
    connect(m_client, &ServiceClient::connectedChanged, this, [this](bool connected) {
        m_status->setText(connected ? tr("Служба працює ✔") : tr("Служба не запущена"));
        m_start->setVisible(!connected);
        if (connected)
            loadStats();
    });
    connect(m_client, &ServiceClient::stateChanged, this, &MainWindow::loadStats);

    m_status->setText(tr("Підключення до служби..."));
    m_client->start();
}

void MainWindow::startService()
{
    QString error;
    if (!ServiceLauncher::launch(&error))
        QMessageBox::warning(this, "Stasis", error);
}

void MainWindow::loadStats()
{
    m_client->send(Protocol::Cmd::Stats, {}, [this](bool ok, const QJsonValue &data, const QString &) {
        if (!ok)
            return;
        const QJsonObject stats = data.toObject();
        QMap<QDate, qint64> days;
        for (const QJsonValue &v : stats.value("days").toArray())
            days[QDate::fromString(v["date"].toString(), Qt::ISODate)] = v["secs"].toInteger();
        m_heatmap->setData(days);
        m_summary->setText(tr("Сьогодні: %1 хв · Серія: %2 дн. · Найдовша: %3 дн.")
                               .arg(stats.value("todaySecs").toInteger() / 60)
                               .arg(stats.value("currentStreak").toInt())
                               .arg(stats.value("longestStreak").toInt()));
    });
}
