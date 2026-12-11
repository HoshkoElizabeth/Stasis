#include "NowPage.h"

#include <QButtonGroup>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QLabel>
#include <QLocale>
#include <QPushButton>
#include <QScrollArea>
#include <QShortcut>
#include <QStackedWidget>
#include <QVBoxLayout>

#include "AppState.h"
#include "protocol/Protocol.h"
#include "theme/Theme.h"
#include "widgets/Elements.h"
#include "widgets/AppShelf.h"
#include "widgets/ProfileTile.h"
#include "widgets/SessionSentence.h"
#include "widgets/StasisDial.h"
#include "widgets/Telemetry.h"

using namespace Theme;

namespace {

QString todaySubtitle()
{
    return QLocale().toString(QDate::currentDate(), "dddd, MMMM d");
}

const char *kIdleIntro = "Choose a space here, set the time on the right.";

} // namespace

NowPage::NowPage(AppState *state, QWidget *parent)
    : Spread(1, "Now", parent)
    , m_state(state)
{
    // ліва сторінка
    m_header = new PageHeader(1, "Now", todaySubtitle(), this);
    left()->addWidget(m_header);
    left()->addSpacing(22);
    m_intro = new DropCap(kIdleIntro, this);
    left()->addWidget(m_intro);
    left()->addSpacing(22);

    m_leftPanels = new QStackedWidget(this);
    m_leftPanels->addWidget(buildChooser());
    m_leftPanels->addWidget(buildLedger());
    m_leftPanels->addWidget(buildEmpty());
    left()->addWidget(m_leftPanels, 1);

    // права сторінка
    m_dial = new StasisDial(this);
    m_dial->setFixedHeight(340);
    right()->addWidget(m_dial, 0, Qt::AlignHCenter);
    right()->addSpacing(14);
    m_rightPanels = new QStackedWidget(this);
    m_rightPanels->addWidget(buildEnterControls());
    m_rightPanels->addWidget(new QWidget(this));
    right()->addWidget(m_rightPanels, 1);


    connect(m_state, &AppState::statusChanged, this, &NowPage::refresh);
    connect(m_state, &AppState::profilesChanged, this, [this] {
        rebuildTiles();
        refresh();
    });
    connect(m_state, &AppState::schedulesChanged, this, &NowPage::refreshAgenda);
    connect(m_state, &AppState::connectionChanged, this, [this](bool connected) {
        m_dial->setDormant(!connected);
        if (connected)
            refreshAgenda();
    });

    m_clock.setInterval(60 * 1000);
    connect(&m_clock, &QTimer::timeout, this, [this] {
        m_header->setSubtitle(todaySubtitle());
        refreshAgenda();
    });
    m_clock.start();

    m_dial->setDormant(true);
    refresh();
}

QWidget *NowPage::buildChooser()
{
    auto *panel = new QWidget(this);
    auto *v = new QVBoxLayout(panel);
    v->setContentsMargins(0, 0, 0, 0);
    v->setSpacing(0);
    v->addWidget(label("Spaces", sans(14, QFont::Medium), Color::text, panel));
    v->addSpacing(8);

    auto *scroll = new QScrollArea(panel);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    auto *host = new QWidget(scroll);
    m_tilesLayout = new QVBoxLayout(host);
    m_tilesLayout->setContentsMargins(0, 0, 0, 0);
    m_tilesLayout->setSpacing(2);
    m_tilesLayout->addStretch();
    scroll->setWidget(host);
    v->addWidget(scroll, 1);

    m_tiles = new QButtonGroup(this);
    m_tiles->setExclusive(true);
    connect(m_tiles, &QButtonGroup::idClicked, this, [this](int id) {
        m_selectedProfile = id;
        updateEnterButton();
    });
    return panel;
}

QWidget *NowPage::buildLedger()
{
    auto *panel = new QWidget(this);
    auto *v = new QVBoxLayout(panel);
    v->setContentsMargins(0, 0, 0, 0);
    v->setSpacing(4);

    m_telemetry = new SessionTelemetry(panel);
    v->addWidget(m_telemetry);
    v->addSpacing(18);

    m_sleeping = new AppShelf(panel);
    m_sleeping->setEditable(false);
    m_sleeping->setAsleep(true);
    v->addWidget(m_sleeping);
    v->addSpacing(14);

    m_strictNote = label({}, sans(15), Color::accentBright, panel);
    m_strictNote->setWordWrap(true);
    v->addWidget(m_strictNote);
    v->addSpacing(14);

    auto *buttons = new QHBoxLayout;
    m_stop = makeButton("End session", "danger", panel);
    buttons->addWidget(m_stop);
    buttons->addStretch();
    v->addLayout(buttons);
    v->addStretch();

    connect(m_stop, &QPushButton::clicked, this, &NowPage::stop);
    return panel;
}

QWidget *NowPage::buildEmpty()
{
    auto *panel = new QWidget(this);
    auto *v = new QVBoxLayout(panel);
    v->setContentsMargins(0, 0, 0, 0);
    v->addWidget(label("No spaces yet", display(20), Color::text, panel));
    v->addSpacing(10);
    auto *text = label("A space is a list of sites to block and apps to pause. Make one to get started.",
                       sans(15), Color::textSoft, panel);
    text->setWordWrap(true);
    v->addWidget(text);
    v->addSpacing(20);
    auto *row = new QHBoxLayout;
    auto *create = makeButton("Create a space", "primary", panel);
    row->addWidget(create);
    row->addStretch();
    v->addLayout(row);
    v->addStretch();
    connect(create, &QPushButton::clicked, this, [this] { emit requestPage(1); });
    return panel;
}

QWidget *NowPage::buildEnterControls()
{
    auto *panel = new QWidget(this);
    auto *v = new QVBoxLayout(panel);
    v->setContentsMargins(0, 0, 0, 0);
    v->setSpacing(0);

    // налаштування — одним реченням зі словами, які можна натиснути
    m_sentence = new SessionSentence(panel);
    v->addWidget(m_sentence);
    v->addSpacing(22);

    m_enter = makeButton("Start", "primary", panel);
    v->addWidget(m_enter);
    v->addStretch();

    connect(m_sentence, &SessionSentence::profileChosen, this, [this](int id) {
        m_selectedProfile = id;
        if (QAbstractButton *b = m_tiles->button(id))
            b->setChecked(true);
        updateEnterButton();
    });
    connect(m_enter, &QPushButton::clicked, this, &NowPage::enter);
    // Ctrl+Enter — почати вибране середовище, коли відкрито цю сторінку
    auto *start = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_Return), this);
    start->setContext(Qt::WidgetWithChildrenShortcut);
    connect(start, &QShortcut::activated, this, [this] {
        if (m_enter->isVisible() && m_enter->isEnabled())
            enter();
    });
    m_enter->setToolTip("Ctrl+Enter");
    return panel;
}

void NowPage::rebuildTiles()
{
    for (ProfileTile *t : std::as_const(m_tileList)) {
        m_tiles->removeButton(t);
        t->deleteLater();
    }
    m_tileList.clear();

    const QList<Profile> &profiles = m_state->profiles();
    bool selectedExists = false;
    for (const Profile &profile : profiles) {
        auto *tile = new ProfileTile(profile, this);
        m_tiles->addButton(tile, profile.id);
        m_tilesLayout->insertWidget(m_tilesLayout->count() - 1, tile);
        m_tileList << tile;
        if (profile.id == m_selectedProfile) {
            tile->setChecked(true);
            selectedExists = true;
        }
    }
    if (!selectedExists && !m_tileList.isEmpty()) {
        m_tileList.first()->setChecked(true);
        m_selectedProfile = m_tileList.first()->profile().id;
    }
    updateEnterButton();
}

void NowPage::updateEnterButton()
{
    const auto profile = m_state->profile(m_selectedProfile);
    m_enter->setEnabled(profile.has_value());
    m_enter->setText("Start");
    QList<QPair<int, QString>> names;
    for (const Profile &p : m_state->profiles())
        names << qMakePair(p.id, p.name);
    m_sentence->setProfiles(names);
    m_sentence->setProfile(m_selectedProfile);
}

void NowPage::refresh()
{
    if (!m_state->isConnected()) {
        m_dial->setDormant(true);
        return;
    }
    m_dial->setDormant(false);

    if (m_state->isActive()) {
        const QJsonObject &s = m_state->status();
        const QString name = s.value("profileName").toString();
        const QDateTime start = m_state->startedAt();
        const QDateTime end = m_state->endsAt();
        const bool strict = m_state->isStrict();

        m_dial->setSession(name, start, end, strict);
        m_header->setSubtitle(QString("%1, since %2").arg(name, start.toString("HH:mm")));
        m_intro->setText({});
        const auto profile = m_state->profile(m_state->activeProfileId());
        m_sleeping->setApps(profile ? profile->frozenProcesses : QStringList());
        m_sleeping->setVisible(profile && !profile->frozenProcesses.isEmpty());
        const QString source = s.value("source").toString();
        m_telemetry->setSession(s.value("blockedCount").toInt(), s.value("suspendedCount").toInt(), start, end,
                                source == "schedule" ? "schedule" : source == "restored" ? "restore" : "you", strict);
        m_strictNote->setVisible(false);  // кнопка «Locked until …» вже все каже
        m_strictNote->setText(QString("Locked. You can end it at %1.")
                                  .arg(end.toString("HH:mm")));
        m_stop->setEnabled(!strict);
        m_stop->setText(strict ? QString("Locked until %1").arg(end.toString("HH:mm")) : QString("End session"));
        m_leftPanels->setCurrentIndex(1);
        m_rightPanels->setCurrentIndex(1);
    } else {
        m_dial->setIdle();
        m_header->setSubtitle(todaySubtitle());
        m_intro->setText(kIdleIntro);
        const bool empty = m_state->profiles().isEmpty();
        m_leftPanels->setCurrentIndex(empty ? 2 : 0);
        m_rightPanels->setCurrentIndex(empty ? 1 : 0);
    }

    for (ProfileTile *t : std::as_const(m_tileList))
        t->setLive(t->profile().id == m_state->activeProfileId());
}

void NowPage::refreshAgenda()
{
    if (!m_state->isConnected())
        return;
    const QDate today = QDate::currentDate();
    m_state->request(Protocol::Cmd::Agenda,
                     { { "from", today.toString(Qt::ISODate) }, { "to", today.addDays(7).toString(Qt::ISODate) } },
                     [this](const QJsonValue &data) {
                         const QDateTime now = QDateTime::currentDateTime();
                         for (const QJsonValue &v : data.toArray()) {
                             const QJsonObject o = v.toObject();
                             const QDateTime start = QDateTime::fromString(o.value("start").toString(), Qt::ISODate);
                             if (start <= now)
                                 continue;
                             const QString when = now.date() == start.date()           ? start.toString("HH:mm")
                                                  : now.date().addDays(1) == start.date() ? "tomorrow " + start.toString("HH:mm")
                                                                                          : QLocale().toString(start, "ddd HH:mm");
                             m_dial->setNext(o.value("profileName").toString(), start, when,
                                             profileColor(o.value("profileId").toInt(-1)));
                             return;
                         }
                         m_dial->clearNext();
                     },
                     [](const QString &) {});
}

void NowPage::enter()
{
    const auto profile = m_state->profile(m_selectedProfile);
    if (!profile)
        return;
    const int minutes = qMax(0, m_sentence->minutes());
    const bool strict = m_sentence->locked();
    m_enter->setEnabled(false);
    m_state->request(Protocol::Cmd::Activate, { { "id", profile->id }, { "minutes", minutes }, { "strict", strict } },
                     [this, name = profile->name](const QJsonValue &) {
                         m_enter->setEnabled(true);
                         m_state->notify(QString("Started %1").arg(name));
                         m_state->refreshStatus();
                     },
                     [this](const QString &error) {
                         m_enter->setEnabled(true);
                         m_state->notify(error, true);
                     });
}

void NowPage::stop()
{
    m_state->request(Protocol::Cmd::Stop, {}, [this](const QJsonValue &) {
        m_state->notify("Session ended");
        m_state->refreshStatus();
    });
}
