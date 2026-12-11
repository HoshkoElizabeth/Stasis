#include "OfflinePage.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

#include "theme/Theme.h"
#include "widgets/Elements.h"
#include "widgets/StasisDial.h"

using namespace Theme;

OfflinePage::OfflinePage(QWidget *parent)
    : Spread(0, "Prologue", parent)
{
    left()->addWidget(label("Setup", caps(9), Color::accent, this));
    left()->addSpacing(6);
    auto *title = label("Service isn't running", display(34, QFont::Bold), Color::text, this);
    left()->addWidget(title);
    left()->addSpacing(24);
    left()->addWidget(new DropCap("Blocking sites and pausing apps needs admin rights, so that part runs as a "
                                  "separate background service.",
                                  this));
    left()->addSpacing(26);

    auto *row = new QHBoxLayout;
    auto *start = makeButton("Start service", "primary", this);
    start->setMinimumWidth(210);
    row->addWidget(start);
    row->addStretch();
    left()->addLayout(row);
    left()->addSpacing(14);
    left()->addWidget(label("This page updates by itself once it's up.", sans(13), Color::muted, this));
    left()->addStretch();

    auto *dial = new StasisDial(this);
    dial->setDormant(true);
    dial->setFixedSize(340, 340);
    right()->addStretch();
    right()->addWidget(dial, 0, Qt::AlignHCenter);
    right()->addStretch();

    connect(start, &QPushButton::clicked, this, &OfflinePage::startRequested);
}
