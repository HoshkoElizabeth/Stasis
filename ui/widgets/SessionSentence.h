#ifndef SESSIONSENTENCE_H
#define SESSIONSENTENCE_H

#include <QList>
#include <QPair>
#include <QRectF>
#include <QTimer>
#include <QWidget>

// налаштування сесії одним реченням з клікабельними словами:
// «Deep work for 50 min, until 00:18. You can stop early.»
class SessionSentence : public QWidget
{
    Q_OBJECT

public:
    explicit SessionSentence(QWidget *parent = nullptr);

    void setProfiles(const QList<QPair<int, QString>> &profiles);
    void setProfile(int id);
    int profile() const { return m_profileId; }
    int minutes() const { return m_minutes; }
    bool locked() const { return m_locked && m_minutes > 0; }

    bool hasHeightForWidth() const override { return true; }
    int heightForWidth(int width) const override;
    QSize sizeHint() const override { return { 440, heightForWidth(440) }; }

signals:
    void profileChosen(int id);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void leaveEvent(QEvent *event) override;

private:
    enum Kind { Plain, ProfileToken, DurationToken, LockToken };
    struct Piece { QString text; Kind kind; bool lineBreak = false; };
    struct Placed { QRectF rect; Kind kind; QString text; };

    QList<Piece> pieces() const;
    QList<Placed> layout(int width) const;
    void openProfileMenu(const QPoint &at);
    void openDurationMenu(const QPoint &at);

    QList<QPair<int, QString>> m_profiles;
    int m_profileId = -1;
    int m_minutes = 50;
    bool m_locked = false;
    int m_hover = -1;  // Kind токена під курсором
    QTimer m_clock;
};

#endif // SESSIONSENTENCE_H
