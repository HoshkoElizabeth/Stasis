#ifndef OFFLINEPAGE_H
#define OFFLINEPAGE_H

#include "widgets/Book.h"

// пролог: служба не запущена — пояснення, кнопка запуску, «новий місяць»
class OfflinePage : public Spread
{
    Q_OBJECT

public:
    explicit OfflinePage(QWidget *parent = nullptr);

signals:
    void startRequested();
};

#endif // OFFLINEPAGE_H
