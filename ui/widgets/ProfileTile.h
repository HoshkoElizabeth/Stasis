#ifndef PROFILETILE_H
#define PROFILETILE_H

#include <QAbstractButton>

#include "model/Profile.h"

// середовище як рядок змісту книги
class ProfileTile : public QAbstractButton
{
    Q_OBJECT

public:
    explicit ProfileTile(const Profile &profile, QWidget *parent = nullptr);

    const Profile &profile() const { return m_profile; }
    void setLive(bool live);  // у цьому середовищі зараз
    QSize sizeHint() const override { return { 360, 56 }; }
    QSize minimumSizeHint() const override { return { 240, 56 }; }

protected:
    void paintEvent(QPaintEvent *event) override;
    void enterEvent(QEnterEvent *event) override;
    void leaveEvent(QEvent *event) override;

private:
    Profile m_profile;
    bool m_hover = false;
    bool m_live = false;
};

QString profileSummary(const Profile &profile);

#endif // PROFILETILE_H
