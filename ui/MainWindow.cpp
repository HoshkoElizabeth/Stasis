#include "MainWindow.h"

#include <QGraphicsOpacityEffect>
#include <QGuiApplication>
#include <QScreen>
#include <QPropertyAnimation>
#include <QShortcut>
#include <QStackedWidget>

#include "AppState.h"
#include "ServiceClient.h"
#include "launcher/ServiceLauncher.h"
#include "pages/NowPage.h"
#include "pages/OfflinePage.h"
#include "pages/ProfilesPage.h"
#include "pages/SchedulePage.h"
#include "pages/StatsPage.h"
#include "protocol/Protocol.h"
#include "theme/Theme.h"
#include "widgets/Book.h"
#include "widgets/Elements.h"

namespace {

const int kOfflinePage = 4;

QString shortClock(qint64 secs)
{
    secs = qMax<qint64>(0, secs);
    return QString("%1:%2:%3")
        .arg(secs / 3600)
        .arg((secs % 3600) / 60, 2, 10, QChar('0'))
        .arg(secs % 60, 2, 10, QChar('0'));
}

} // namespace

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_client(new ServiceClient(Protocol::kServerName, this))
    , m_state(new AppState(m_client, this))
{
    setWindowTitle("Stasis");
    // на ноутбуках із масштабуванням 125–150% екран буває нижчим за 800 точок:
    // вікно не повинно ховати низ під панеллю задач
    const QRect avail = QGuiApplication::primaryScreen()->availableGeometry();
    const int frame = 48;  // заголовок і рамка вікна
    setMinimumSize(qMin(1100, avail.width()), qMin(660, avail.height() - frame));
    resize(qMin(1340, avail.width() - 40), qMin(880, avail.height() - frame));
    move(avail.left() + (avail.width() - width()) / 2,
         avail.top() + qMax(0, (avail.height() - height() - frame) / 2));

    m_desk = new Desk(this);
    setCentralWidget(m_desk);
    QStackedWidget *stack = m_desk->stack();

    auto *now = new NowPage(m_state, stack);
    auto *profiles = new ProfilesPage(m_state, stack);
    auto *offline = new OfflinePage(stack);
    m_spreads = { now, profiles, new SchedulePage(m_state, stack), new StatsPage(m_state, stack), offline };
    for (Spread *s : std::as_const(m_spreads))
        stack->addWidget(s);
    stack->setCurrentIndex(kOfflinePage);

    m_toast = new Toast(m_desk);

    connect(m_desk, &Desk::navigate, this, &MainWindow::showPage);
    connect(now, &NowPage::requestPage, this, [this, profiles](int index) {
        showPage(index);
        if (index == 1)
            profiles->startNew();
    });
    connect(offline, &OfflinePage::startRequested, this, &MainWindow::startService);
    connect(m_state, &AppState::connectionChanged, this, &MainWindow::onConnectionChanged);
    connect(m_state, &AppState::message, m_toast, &Toast::show);
    connect(m_state, &AppState::statusChanged, this, &MainWindow::updateHeadNotes);

    m_tick.setInterval(1000);
    connect(&m_tick, &QTimer::timeout, this, &MainWindow::updateHeadNotes);
    m_tick.start();

    // Ctrl+1…4 — розділи, Ctrl+N — нове середовище
    for (int i = 0; i < 4; ++i)
        connect(new QShortcut(QKeySequence(Qt::CTRL | Qt::Key(Qt::Key_1 + i)), this), &QShortcut::activated, this,
                [this, i] {
                    if (m_state->isConnected())
                        showPage(i);
                });
    connect(new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_N), this), &QShortcut::activated, this, [this, profiles] {
        if (!m_state->isConnected())
            return;
        showPage(1);
        profiles->startNew();
    });

    m_desk->setTabsEnabled(false);
    m_client->start();
}

void MainWindow::showEvent(QShowEvent *event)
{
    QMainWindow::showEvent(event);
    Theme::styleWindowFrame(this);
}

void MainWindow::showPage(int index)
{
    m_page = index;
    m_desk->setCurrent(index);
    if (!m_state->isConnected() || m_desk->stack()->currentIndex() == index)
        return;
    m_desk->stack()->setCurrentIndex(index);

    // нова сторінка плавно проявляється
    QWidget *page = m_desk->stack()->currentWidget();
    auto *effect = new QGraphicsOpacityEffect(page);
    page->setGraphicsEffect(effect);
    auto *anim = new QPropertyAnimation(effect, "opacity", page);
    anim->setDuration(260);
    anim->setStartValue(0.0);
    anim->setEndValue(1.0);
    anim->setEasingCurve(QEasingCurve::OutCubic);
    connect(anim, &QPropertyAnimation::finished, page, [page] { page->setGraphicsEffect(nullptr); });
    anim->start(QAbstractAnimation::DeleteWhenStopped);
}

void MainWindow::onConnectionChanged(bool connected)
{
    m_desk->setTabsEnabled(connected);
    m_desk->stack()->setCurrentIndex(connected ? m_page : kOfflinePage);
    m_desk->setOnline(connected);
    updateHeadNotes();
}

void MainWindow::updateHeadNotes()
{
    // поточна сесія праворуч угорі
    if (!m_state->isActive()) {
        m_desk->setSession({}, {}, -1, false);
        return;
    }
    const QDateTime now = QDateTime::currentDateTime();
    const QDateTime start = m_state->startedAt();
    const QDateTime end = m_state->endsAt();
    const QString name = m_state->status().value("profileName").toString();
    if (end.isValid() && start < end) {
        const qreal progress = qBound<qreal>(0, start.msecsTo(now) / qreal(start.msecsTo(end)), 1);
        m_desk->setSession(name, shortClock(now.secsTo(end)), progress, m_state->isStrict());
    } else {
        m_desk->setSession(name, shortClock(start.secsTo(now)), -1, false);
    }
}

void MainWindow::startService()
{
    QString error;
    if (!ServiceLauncher::launch(&error))
        m_state->notify(error, true);
    else
        m_state->notify("Starting service…");
}
