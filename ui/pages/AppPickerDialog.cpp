#include "AppPickerDialog.h"

#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPainter>
#include <QPushButton>
#include <QStyledItemDelegate>
#include <QVBoxLayout>

#include "apps/AppCatalog.h"
#include "theme/Theme.h"
#include "widgets/Elements.h"

using namespace Theme;

namespace {

enum Role { ExeRole = Qt::UserRole + 1, HeaderRole, AddedRole };

// рядок списку: іконка, назва, назва процесу праворуч
class AppDelegate : public QStyledItemDelegate
{
public:
    using QStyledItemDelegate::QStyledItemDelegate;

    QSize sizeHint(const QStyleOptionViewItem &, const QModelIndex &index) const override
    {
        return { 300, index.data(HeaderRole).toBool() ? 34 : 46 };
    }

    void paint(QPainter *p, const QStyleOptionViewItem &option, const QModelIndex &index) const override
    {
        p->save();
        p->setRenderHint(QPainter::Antialiasing);
        const QRect r = option.rect;
        if (index.data(HeaderRole).toBool()) {
            p->setFont(caps(8));
            p->setPen(Color::accent);
            p->drawText(r.adjusted(10, 8, 0, 0), Qt::AlignLeft | Qt::AlignVCenter, index.data().toString());
            p->restore();
            return;
        }
        const bool added = index.data(AddedRole).toBool();
        const bool selected = option.state & QStyle::State_Selected;
        const bool hover = option.state & QStyle::State_MouseOver;
        if (selected || hover) {
            p->setPen(selected ? QPen(withAlpha(Color::accent, 140), 1) : Qt::NoPen);
            p->setBrush(selected ? withAlpha(Color::accent, 26) : withAlpha(Color::text, 6));
            p->drawRoundedRect(QRectF(r).adjusted(2.5, 2.5, -2.5, -2.5), 10, 10);
        }

        const QString exe = index.data(ExeRole).toString();
        const QRect iconRect(r.left() + 12, r.center().y() - 14, 28, 28);
        const QIcon icon = AppCatalog::instance().icon(exe);
        if (!icon.isNull()) {
            p->drawPixmap(iconRect, icon.pixmap(QSize(28, 28), p->device()->devicePixelRatioF()));
        } else {
            p->setPen(QPen(withAlpha(Color::text, 60), 1));
            p->setBrush(withAlpha(Color::text, 10));
            p->drawRoundedRect(iconRect.adjusted(1, 1, -1, -1), 8, 8);
            p->setFont(display(11, QFont::Medium));
            p->setPen(Color::textSoft);
            p->drawText(iconRect, Qt::AlignCenter, monogram(AppCatalog::baseName(exe)));
        }

        p->setFont(mono(11));
        const QString right = added ? QString("added") : exe;
        const int rightW = p->fontMetrics().horizontalAdvance(right);
        p->setPen(added ? Color::faint : Color::muted);
        p->drawText(QRect(r.right() - rightW - 14, r.top(), rightW, r.height()), Qt::AlignVCenter, right);

        p->setFont(sans(14));
        p->setPen(added ? Color::faint : Color::text);
        const int nameW = r.width() - 60 - rightW - 28;
        p->drawText(QRect(iconRect.right() + 12, r.top(), nameW, r.height()), Qt::AlignVCenter,
                    p->fontMetrics().elidedText(index.data().toString(), Qt::ElideRight, nameW));
        p->restore();
    }
};

QString normalizeExe(QString text)
{
    text = text.trimmed();
#ifdef Q_OS_WIN
    if (!text.isEmpty() && !text.endsWith(".exe", Qt::CaseInsensitive))
        text += ".exe";
#endif
    return text;
}

} // namespace

AppPickerDialog::AppPickerDialog(const QStringList &alreadyAdded, QWidget *parent)
    : QDialog(parent)
    , m_existing(alreadyAdded)
{
    setWindowTitle("Add apps");
    setModal(true);
    resize(560, 640);

    auto *v = new QVBoxLayout(this);
    v->setContentsMargins(32, 28, 32, 24);
    v->setSpacing(0);
    v->addWidget(label("Add apps", display(24, QFont::Light), Color::text, this));
    v->addSpacing(6);
    v->addWidget(label("Paused while the session runs.", sans(14), Color::muted, this));
    v->addSpacing(18);

    m_search = new QLineEdit(this);
    m_search->setPlaceholderText("Search or type a process name");
    m_search->setClearButtonEnabled(true);
    v->addWidget(m_search);
    v->addSpacing(12);

    m_list = new QListWidget(this);
    m_list->setItemDelegate(new AppDelegate(m_list));
    m_list->setSelectionMode(QAbstractItemView::MultiSelection);
    m_list->setMouseTracking(true);
    m_list->setFrameShape(QFrame::NoFrame);
    m_list->setStyleSheet("QListWidget { background: transparent; outline: none; }");
    m_list->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    v->addWidget(m_list, 1);
    v->addSpacing(16);

    auto *buttons = new QHBoxLayout;
    auto *browse = makeButton("Browse for .exe", "quiet", this);
    auto *cancel = makeButton("Cancel", "quiet", this);
    m_add = makeButton("Add", "primary", this);
    m_add->setMinimumWidth(120);
    buttons->addWidget(browse);
    buttons->addStretch();
    buttons->addWidget(cancel);
    buttons->addWidget(m_add);
    v->addLayout(buttons);

    connect(m_search, &QLineEdit::textChanged, this, &AppPickerDialog::populate);
    connect(m_list, &QListWidget::itemSelectionChanged, this, [this] {
        const int n = m_list->selectedItems().size();
        m_add->setText(n > 1 ? QString("Add %1 apps").arg(n) : QString("Add"));
        m_add->setEnabled(n > 0);
    });
    connect(m_list, &QListWidget::itemDoubleClicked, this, [this](QListWidgetItem *item) {
        if (!item->data(HeaderRole).toBool() && !item->data(AddedRole).toBool()) {
            item->setSelected(true);
            accept();
        }
    });
    connect(browse, &QPushButton::clicked, this, &AppPickerDialog::browse);
    connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
    connect(m_add, &QPushButton::clicked, this, &AppPickerDialog::accept);

    m_add->setEnabled(false);
    populate();
}

void AppPickerDialog::showEvent(QShowEvent *event)
{
    QDialog::showEvent(event);
    styleWindowFrame(this);
    m_search->setFocus();
}

void AppPickerDialog::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    paintBackdrop(p, rect());
}

void AppPickerDialog::populate()
{
    QStringList keep;
    for (QListWidgetItem *item : m_list->selectedItems())
        keep << item->data(ExeRole).toString();
    m_list->clear();

    const QString query = m_search->text().trimmed();
    auto matches = [&](const AppInfo &a) {
        return query.isEmpty() || a.name.contains(query, Qt::CaseInsensitive) || a.exe.contains(query, Qt::CaseInsensitive);
    };
    auto addHeader = [&](const QString &text) {
        auto *h = new QListWidgetItem(text, m_list);
        h->setData(HeaderRole, true);
        h->setFlags(Qt::NoItemFlags);
    };
    QStringList shown;
    auto addApp = [&](const QString &name, const QString &exe) {
        auto *item = new QListWidgetItem(name, m_list);
        item->setData(ExeRole, exe);
        const bool added = m_existing.contains(exe, Qt::CaseInsensitive);
        item->setData(AddedRole, added);
        if (added)
            item->setFlags(Qt::ItemIsEnabled);
        item->setSelected(keep.contains(exe));
        shown << exe.toLower();
    };

    // свій варіант: якщо такої назви в списках немає
    if (!query.isEmpty()) {
        const QString custom = normalizeExe(query);
        bool known = false;
        for (const AppInfo &a : AppCatalog::instance().installed() + AppCatalog::instance().running())
            known = known || a.exe.compare(custom, Qt::CaseInsensitive) == 0;
        if (!known) {
            addHeader("Process name");
            addApp(QString("Use “%1”").arg(custom), custom);
        }
    }

    QList<AppInfo> running;
    for (const AppInfo &a : AppCatalog::instance().running())
        if (matches(a))
            running << a;
    if (!running.isEmpty()) {
        addHeader("Running now");
        for (const AppInfo &a : running)
            addApp(AppCatalog::instance().displayName(a.exe), a.exe);
    }

    QList<AppInfo> installed;
    for (const AppInfo &a : AppCatalog::instance().installed())
        if (matches(a) && !shown.contains(a.exe.toLower()))
            installed << a;
    if (!installed.isEmpty()) {
        addHeader("Installed");
        for (const AppInfo &a : installed)
            addApp(a.name, a.exe);
    }
}

void AppPickerDialog::browse()
{
#ifdef Q_OS_WIN
    const QString filter = "Programs (*.exe)";
#else
    const QString filter = "All files (*)";
#endif
    const QString path = QFileDialog::getOpenFileName(this, "Choose a program", {}, filter);
    if (path.isEmpty())
        return;
    m_selected = { QFileInfo(path).fileName() };
    QDialog::accept();
}

void AppPickerDialog::accept()
{
    m_selected.clear();
    for (QListWidgetItem *item : m_list->selectedItems())
        if (!item->data(AddedRole).toBool())
            m_selected << item->data(ExeRole).toString();
    if (!m_selected.isEmpty())
        QDialog::accept();
}
