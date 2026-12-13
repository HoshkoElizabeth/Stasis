#include "ProfilesPage.h"

#include <QButtonGroup>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QRegularExpression>
#include <QScrollArea>
#include <QVBoxLayout>

#include "AppState.h"
#include "protocol/Protocol.h"
#include "theme/Theme.h"
#include "widgets/Elements.h"
#include "widgets/AppShelf.h"
#include "widgets/ProfileTile.h"

using namespace Theme;

namespace {

QStringList lines(const QPlainTextEdit *edit, bool domains)
{
    QStringList result;
    for (QString line : edit->toPlainText().split('\n')) {
        line = line.trimmed();
        if (domains) {
            line = line.toLower();
            line.remove(QRegularExpression("^[a-z]+://"));
            line = line.section('/', 0, 0);
        }
        if (!line.isEmpty() && !result.contains(line))
            result << line;
    }
    return result;
}

QLabel *fieldLabel(const QString &text, QWidget *parent)
{
    return label(text, caps(9), Color::accent, parent);
}

QLabel *hint(const QString &text, QWidget *parent)
{
    auto *l = label(text, sans(13), Color::muted, parent);
    l->setWordWrap(true);
    return l;
}

} // namespace

ProfilesPage::ProfilesPage(AppState *state, QWidget *parent)
    : Spread(2, "Spaces", parent)
    , m_state(state)
    , m_tiles(new QButtonGroup(this))
{
    // ліва сторінка: зміст
    left()->addWidget(new PageHeader(2, "Spaces", "What gets blocked, and when you ask for it", this));
    left()->addSpacing(22);

    auto *contentsRow = new QHBoxLayout;
    contentsRow->addWidget(label("All spaces", sans(14, QFont::Medium), Color::text, this));
    contentsRow->addStretch();
    auto *add = makeButton("+  New space", "quiet", this);
    contentsRow->addWidget(add);
    left()->addLayout(contentsRow);
    left()->addSpacing(6);

    auto *scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    auto *listHost = new QWidget(scroll);
    m_list = new QVBoxLayout(listHost);
    m_list->setContentsMargins(0, 0, 0, 0);
    m_list->setSpacing(2);
    m_list->addStretch();
    scroll->setWidget(listHost);
    left()->addWidget(scroll, 1);

    // права сторінка: редактор
    buildEditor();

    m_tiles->setExclusive(true);
    connect(m_tiles, &QButtonGroup::idClicked, this, &ProfilesPage::select);
    connect(add, &QPushButton::clicked, this, &ProfilesPage::startNew);
    connect(m_state, &AppState::profilesChanged, this, &ProfilesPage::rebuildList);
    connect(m_state, &AppState::statusChanged, this, &ProfilesPage::updateLock);

    m_disarm.setSingleShot(true);
    m_disarm.setInterval(3500);
    connect(&m_disarm, &QTimer::timeout, this, [this] {
        m_deleteArmed = false;
        m_delete->setText("Delete");
    });

    startNew();
}

void ProfilesPage::buildEditor()
{
    m_editorKicker = label({}, caps(9), Color::accent, this);
    m_editorTitle = label({}, display(26, QFont::Medium), Color::text, this);
    right()->addWidget(m_editorKicker);
    right()->addSpacing(8);
    right()->addWidget(m_editorTitle);
    right()->addSpacing(6);
    m_lockNote = label("This one is running. End the session to edit it.", sans(14),
                       Color::accentBright, this);
    m_lockNote->setWordWrap(true);
    right()->addWidget(m_lockNote);
    right()->addSpacing(18);

    m_form = new QWidget(this);
    auto *f = new QVBoxLayout(m_form);
    f->setContentsMargins(0, 0, 0, 0);
    f->setSpacing(0);

    f->addWidget(fieldLabel("Name", m_form));
    f->addSpacing(8);
    m_name = new QLineEdit(m_form);
    m_name->setFont(display(16, QFont::Medium));
    m_name->setPlaceholderText("Deep work");
    m_name->setMaxLength(40);
    f->addWidget(m_name);
    f->addSpacing(18);

    auto *sitesCol = new QVBoxLayout;
    sitesCol->setSpacing(8);
    sitesCol->addWidget(fieldLabel("Blocked sites", m_form));
    m_domains = new QPlainTextEdit(m_form);
    m_domains->setFont(mono(13));
    m_domains->setPlaceholderText("youtube.com\ninstagram.com\nreddit.com");
    m_domains->setMinimumHeight(120);
    sitesCol->addWidget(m_domains, 1);
    sitesCol->addWidget(hint("One domain per line. Works in every browser.", m_form));
    f->addLayout(sitesCol, 1);
    f->addSpacing(18);

    f->addWidget(fieldLabel("Paused apps", m_form));
    f->addSpacing(10);
    m_apps = new AppShelf(m_form);
    f->addWidget(m_apps);
    f->addSpacing(6);
    f->addWidget(hint("Paused, not closed. They pick up where they were when the session ends.", m_form));
    f->addSpacing(20);

    auto *buttons = new QHBoxLayout;
    m_delete = makeButton("Delete", "danger", m_form);
    m_save = makeButton("Save", "primary", m_form);
    m_save->setMinimumWidth(150);
    buttons->addWidget(m_delete);
    buttons->addStretch();
    buttons->addWidget(m_save);
    f->addLayout(buttons);

    // на низьких екранах форма прокручується, а не стискається одна в одну
    auto *formScroll = new QScrollArea(this);
    formScroll->setWidgetResizable(true);
    formScroll->setFrameShape(QFrame::NoFrame);
    formScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_form->setMinimumHeight(m_form->sizeHint().height());
    formScroll->setWidget(m_form);
    right()->addWidget(formScroll, 1);

    connect(m_name, &QLineEdit::textEdited, this, [this](const QString &text) {
        if (m_currentId < 0)
            m_editorTitle->setText(text.trimmed().isEmpty() ? QString("New space") : text.trimmed());
    });
    connect(m_save, &QPushButton::clicked, this, &ProfilesPage::save);
    connect(m_delete, &QPushButton::clicked, this, &ProfilesPage::remove);
}

void ProfilesPage::rebuildList()
{
    for (ProfileTile *t : std::as_const(m_tileList)) {
        m_tiles->removeButton(t);
        t->deleteLater();
    }
    m_tileList.clear();

    const QList<Profile> &profiles = m_state->profiles();
    for (const Profile &profile : profiles) {
        auto *tile = new ProfileTile(profile, this);
        tile->setLive(profile.id == m_state->activeProfileId());
        m_tiles->addButton(tile, profile.id);
        m_list->insertWidget(m_list->count() - 1, tile);
        m_tileList << tile;
    }

    if (m_currentId >= 0 && m_state->profile(m_currentId))
        select(m_currentId);
    else if (!profiles.isEmpty())
        select(profiles.first().id);
    else
        startNew();
}

void ProfilesPage::startNew()
{
    m_currentId = -1;
    if (QAbstractButton *b = m_tiles->checkedButton()) {
        m_tiles->setExclusive(false);
        b->setChecked(false);
        m_tiles->setExclusive(true);
    }
    m_editorKicker->setText("New space");
    m_editorTitle->setText("New space");
    m_name->clear();
    m_domains->clear();
    m_apps->setApps({});
    m_delete->hide();
    m_save->setText("Create");
    updateLock();
    m_name->setFocus();
}

void ProfilesPage::select(int profileId)
{
    const auto profile = m_state->profile(profileId);
    if (!profile)
        return;
    m_currentId = profileId;
    if (QAbstractButton *b = m_tiles->button(profileId))
        b->setChecked(true);
    m_editorKicker->setText("Editing");
    m_editorTitle->setText(profile->name);
    m_name->setText(profile->name);
    m_domains->setPlainText(profile->blockedDomains.join('\n'));
    m_apps->setApps(profile->frozenProcesses);
    m_delete->show();
    m_delete->setText("Delete");
    m_deleteArmed = false;
    m_save->setText("Save");
    updateLock();
}

void ProfilesPage::updateLock()
{
    const bool locked = m_currentId >= 0 && m_currentId == m_state->activeProfileId();
    m_lockNote->setVisible(locked);
    m_form->setEnabled(!locked);
    for (ProfileTile *t : std::as_const(m_tileList))
        t->setLive(t->profile().id == m_state->activeProfileId());
}

void ProfilesPage::save()
{
    Profile p;
    p.id = m_currentId;
    p.name = m_name->text().trimmed();
    if (const auto existing = m_state->profile(m_currentId))
        p.icon = existing->icon;  // поле лишається в даних служби, в інтерфейсі не показуємо
    p.blockedDomains = lines(m_domains, true);
    p.frozenProcesses = m_apps->apps();
    if (p.name.isEmpty()) {
        m_state->notify("Name it first", true);
        m_name->setFocus();
        return;
    }
    const bool isNew = m_currentId < 0;
    m_state->request(Protocol::Cmd::SaveProfile, { { "profile", Protocol::toJson(p) } },
                     [this, isNew, name = p.name](const QJsonValue &data) {
                         m_currentId = data.toInt(m_currentId);
                         m_state->notify(isNew ? QString("%1 created").arg(name) : QString("Saved"));
                         m_state->refreshProfiles();
                     });
}

void ProfilesPage::remove()
{
    if (m_currentId < 0)
        return;
    if (!m_deleteArmed) {
        m_deleteArmed = true;
        m_delete->setText("Click again to delete");
        m_disarm.start();
        return;
    }
    m_disarm.stop();
    m_deleteArmed = false;
    m_state->request(Protocol::Cmd::DeleteProfile, { { "id", m_currentId } }, [this](const QJsonValue &) {
        m_currentId = -1;
        m_state->notify("Space deleted");
        m_state->refreshProfiles();
        m_state->schedulesEdited();
    });
}
