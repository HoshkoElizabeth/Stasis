#include "ScheduleDialog.h"

#include <QButtonGroup>
#include <QDateEdit>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QPushButton>
#include <QTimeEdit>
#include <QVBoxLayout>
#include <QEvent>
#include <QLineEdit>
#include <QLocale>
#include <QTimer>

#include "AppState.h"
#include "protocol/Protocol.h"
#include "theme/Theme.h"
#include "widgets/Elements.h"

using namespace Theme;

namespace {
const char *kDayNames[] = { "Mo", "Tu", "We", "Th", "Fr", "Sa", "Su" };

QLabel *fieldLabel(const QString &text, QWidget *parent)
{
    return label(text, caps(9), Color::accent, parent);
}
}

ScheduleDialog::ScheduleDialog(AppState *state, const Schedule &schedule, QWidget *parent,
                               const QDate &suggestedDate)
    : QDialog(parent)
    , m_state(state)
    , m_schedule(schedule)
{
    const bool isNew = schedule.id < 0;
    setWindowTitle(isNew ? "Plan a space" : "Schedule entry");
    setModal(true);
    setMinimumWidth(600);

    auto *v = new QVBoxLayout(this);
    v->setContentsMargins(40, 34, 40, 30);
    v->setSpacing(0);

    v->addWidget(label(isNew ? "New entry" : "Editing", caps(9), Color::accent, this));
    v->addSpacing(2);
    v->addWidget(label(isNew ? "Plan a space" : "Schedule entry", display(24, QFont::Medium), Color::text, this));
    v->addSpacing(16);
    v->addWidget(new Ornament(this));
    v->addSpacing(20);

    // середовище
    v->addWidget(fieldLabel("Space", this));
    v->addSpacing(10);
    auto *profilesFlow = new QGridLayout;
    profilesFlow->setHorizontalSpacing(0);
    profilesFlow->setVerticalSpacing(6);
    m_profiles = new QButtonGroup(this);
    const QList<Profile> &profiles = m_state->profiles();
    for (int i = 0; i < profiles.size(); ++i) {
        const Profile &p = profiles[i];
        auto *chip = makeButton(p.name, "chip", this);
        chip->setCheckable(true);
        m_profiles->addButton(chip, p.id);
        profilesFlow->addWidget(chip, i / 3, i % 3);
        if (p.id == schedule.profileId || (schedule.profileId < 0 && i == 0))
            chip->setChecked(true);
    }
    profilesFlow->setColumnStretch(3, 1);
    v->addLayout(profilesFlow);
    v->addSpacing(22);

    // повторення
    v->addWidget(fieldLabel("When", this));
    v->addSpacing(10);
    auto *repeatRow = new QHBoxLayout;
    repeatRow->setSpacing(0);
    m_repeat = new QButtonGroup(this);
    auto *weekly = makeButton("Every week", "chip", this);
    auto *once = makeButton("Once", "chip", this);
    weekly->setCheckable(true);
    once->setCheckable(true);
    m_repeat->addButton(weekly, 0);
    m_repeat->addButton(once, 1);
    repeatRow->addWidget(weekly);
    repeatRow->addWidget(once);
    repeatRow->addStretch();
    v->addLayout(repeatRow);
    v->addSpacing(12);

    m_daysRow = new QWidget(this);
    auto *daysLayout = new QHBoxLayout(m_daysRow);
    daysLayout->setContentsMargins(0, 0, 0, 0);
    daysLayout->setSpacing(0);
    m_days = new QButtonGroup(this);
    m_days->setExclusive(false);
    for (int d = 0; d < 7; ++d) {
        auto *b = makeButton(QString::fromUtf8(kDayNames[d]), "day", m_daysRow);
        b->setCheckable(true);
        b->setChecked(schedule.days & (1 << d));
        m_days->addButton(b, d);
        daysLayout->addWidget(b);
    }
    daysLayout->addStretch();
    v->addWidget(m_daysRow);

    m_dateRow = new QWidget(this);
    auto *dateLayout = new QHBoxLayout(m_dateRow);
    dateLayout->setContentsMargins(0, 0, 0, 0);
    m_date = new QDateEdit(m_dateRow);
    m_date->setDisplayFormat("MMMM d, yyyy");
    m_date->setButtonSymbols(QAbstractSpinBox::NoButtons);
    // старий одноразовий запис не повинен мовчки переїхати на сьогодні
    QDate minDate = QDate::currentDate();
    if (schedule.isOneTime() && schedule.date.isValid() && schedule.date < minDate)
        minDate = schedule.date;
    m_date->setMinimumDate(minDate);
    m_date->setDate(schedule.isOneTime() ? schedule.date
                    : suggestedDate.isValid() && suggestedDate >= QDate::currentDate() ? suggestedDate
                                                                                       : QDate::currentDate());
    m_date->setFont(display(15));
    m_date->setMinimumWidth(220);
    dateLayout->addWidget(m_date);
    auto *dayHint = label(QString(), sans(13), Color::muted, m_dateRow);
    auto updateHint = [dayHint](const QDate &d) {
        const qint64 diff = QDate::currentDate().daysTo(d);
        dayHint->setText(diff == 0 ? "today" : diff == 1 ? "tomorrow" : QLocale(QLocale::English).dayName(d.dayOfWeek()));
    };
    updateHint(m_date->date());
    connect(m_date, &QDateEdit::dateChanged, dayHint, updateHint);
    dateLayout->addWidget(dayHint);
    dateLayout->addStretch();
    v->addWidget(m_dateRow);
    v->addSpacing(22);

    // час
    auto *timeRow = new QHBoxLayout;
    timeRow->setSpacing(24);
    auto *startCol = new QVBoxLayout;
    startCol->setSpacing(10);
    startCol->addWidget(fieldLabel("Starts", this));
    m_start = new QTimeEdit(this);
    m_start->setDisplayFormat("HH:mm");
    m_start->setButtonSymbols(QAbstractSpinBox::NoButtons);
    m_start->setTime(QTime(0, 0).addSecs(schedule.startMinute * 60));
    m_start->setFont(display(18));
    m_start->setFixedWidth(130);
    startCol->addWidget(m_start);
    timeRow->addLayout(startCol);

    auto *durCol = new QVBoxLayout;
    durCol->setSpacing(10);
    durCol->addWidget(fieldLabel("Lasts", this));
    m_duration = new QTimeEdit(this);
    m_duration->setDisplayFormat("H 'h' mm 'min'");
    m_duration->setButtonSymbols(QAbstractSpinBox::NoButtons);
    // мінімум не ставимо на саме поле: Qt тоді не дає набрати «0 h 05»,
    // бо проміжне «0 h 0» менше мінімуму. Перевіряємо при збереженні.
    m_duration->setTime(QTime(0, 0).addSecs(qBound(5, schedule.durationMinutes, 23 * 60 + 59) * 60));
    m_duration->setFont(display(18));
    m_duration->setFixedWidth(190);
    // Qt 6.12 на Windows з таблицею стилів і без кнопок стискає поле введення
    // до 1 px — час стає невидимим. Тоді розтягуємо поле на всю ширину самі.
    for (QAbstractSpinBox *e : { static_cast<QAbstractSpinBox *>(m_date), static_cast<QAbstractSpinBox *>(m_start),
                                 static_cast<QAbstractSpinBox *>(m_duration) })
        e->installEventFilter(this);
    durCol->addWidget(m_duration);
    timeRow->addLayout(durCol);
    timeRow->addStretch();
    v->addLayout(timeRow);
    v->addSpacing(22);

    m_strict = new Toggle("Lock until it ends", this);
    m_strict->setChecked(schedule.strict);
    m_enabled = new Toggle("Enabled", this);
    m_enabled->setChecked(schedule.enabled);
    v->addWidget(m_strict);
    v->addSpacing(10);
    v->addWidget(m_enabled);
    v->addSpacing(18);

    m_error = label({}, sans(14), Color::danger, this);
    m_error->setWordWrap(true);
    m_error->hide();
    v->addWidget(m_error);
    v->addSpacing(10);

    auto *buttons = new QHBoxLayout;
    m_delete = makeButton("Delete", "danger", this);
    m_delete->setVisible(!isNew);
    auto *cancel = makeButton("Cancel", "quiet", this);
    auto *save = makeButton(isNew ? "Plan it" : "Save", "primary", this);
    save->setMinimumWidth(150);
    save->setDefault(true);
    buttons->addWidget(m_delete);
    buttons->addStretch();
    buttons->addWidget(cancel);
    buttons->addWidget(save);
    v->addLayout(buttons);

    connect(m_repeat, &QButtonGroup::idClicked, this, [this](int id) { setOneTime(id == 1); });
    connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
    connect(save, &QPushButton::clicked, this, &ScheduleDialog::save);
    connect(m_delete, &QPushButton::clicked, this, &ScheduleDialog::remove);

    m_disarm.setSingleShot(true);
    m_disarm.setInterval(3500);
    connect(&m_disarm, &QTimer::timeout, this, [this] {
        m_deleteArmed = false;
        m_delete->setText("Delete");
    });

    (schedule.isOneTime() ? once : weekly)->setChecked(true);
    setOneTime(schedule.isOneTime());
}

void ScheduleDialog::showEvent(QShowEvent *event)
{
    QDialog::showEvent(event);
    styleWindowFrame(this);
}

void ScheduleDialog::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    paintBackdrop(p, rect());
}

void ScheduleDialog::setOneTime(bool oneTime)
{
    m_daysRow->setVisible(!oneTime);
    m_dateRow->setVisible(oneTime);
    adjustSize();
}

void ScheduleDialog::save()
{
    Schedule s = m_schedule;
    s.profileId = m_profiles->checkedId();
    s.days = 0;
    s.date = QDate();
    if (m_repeat->checkedId() == 1) {
        s.date = m_date->date();
    } else {
        for (int d = 0; d < 7; ++d)
            if (m_days->button(d)->isChecked())
                s.days |= 1 << d;
    }
    s.startMinute = m_start->time().hour() * 60 + m_start->time().minute();
    s.durationMinutes = m_duration->time().hour() * 60 + m_duration->time().minute();
    s.strict = m_strict->isChecked();
    s.enabled = m_enabled->isChecked();

    if (s.durationMinutes < 5) {
        m_error->setText("Make it at least 5 minutes");
        m_error->show();
        return;
    }
    if (s.profileId < 0) {
        m_error->setText("Choose a space");
        m_error->show();
        return;
    }
    m_state->request(Protocol::Cmd::SaveSchedule, { { "schedule", Protocol::toJson(s) } },
                     [this](const QJsonValue &) {
                         m_state->schedulesEdited();
                         m_state->notify("Saved");
                         accept();
                     },
                     [this](const QString &error) {
                         m_error->setText(error);
                         m_error->show();
                     });
}

void ScheduleDialog::remove()
{
    if (!m_deleteArmed) {
        m_deleteArmed = true;
        m_delete->setText("Click again to delete");
        m_disarm.start();
        return;
    }
    m_state->request(Protocol::Cmd::DeleteSchedule, { { "id", m_schedule.id } },
                     [this](const QJsonValue &) {
                         m_state->schedulesEdited();
                         m_state->notify("Deleted");
                         accept();
                     },
                     [this](const QString &error) {
                         m_error->setText(error);
                         m_error->show();
                     });
}

bool ScheduleDialog::eventFilter(QObject *watched, QEvent *event)
{
    if (event->type() == QEvent::Resize || event->type() == QEvent::Show) {
        auto *box = qobject_cast<QAbstractSpinBox *>(watched);
        if (box) {
            // після власного розрахунку Qt перевіряємо, чи поле не схлопнулось
            QTimer::singleShot(0, box, [box] {
                auto *edit = box->findChild<QLineEdit *>();
                if (edit && edit->width() < box->width() / 2)
                    edit->setGeometry(0, 0, box->width(), box->height());
            });
        }
    }
    return QDialog::eventFilter(watched, event);
}
