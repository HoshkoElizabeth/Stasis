#ifndef STASISDIAL_H
#define STASISDIAL_H

#include <QDateTime>
#include <QTimer>
#include <QWidget>

// «фаза місяця»: повний на початку сесії, тоншає до серпика, коли час спливає
class StasisDial : public QWidget
{
    Q_OBJECT

public:
    explicit StasisDial(QWidget *parent = nullptr);

    void setIdle();
    void setSession(const QString &name, const QDateTime &start, const QDateTime &end, bool strict);
    void setDormant(bool dormant);  // служба не працює: усе тьмяне, без руху
    // наступна сесія — супутник на орбіті там, де на циферблаті її година
    void setNext(const QString &name, const QDateTime &start, const QString &when, const QColor &color);
    void clearNext();

    QSize sizeHint() const override { return { 420, 420 }; }
    QSize minimumSizeHint() const override { return { 320, 320 }; }
    bool hasHeightForWidth() const override { return true; }
    int heightForWidth(int w) const override { return w; }

protected:
    void paintEvent(QPaintEvent *event) override;
    void showEvent(QShowEvent *event) override;
    void hideEvent(QHideEvent *event) override;

private:
    void drawDigits(QPainter &p, const QString &text, const QPointF &center, const QFont &font, const QColor &color);
    void drawLock(QPainter &p, const QPointF &center, qreal size, const QColor &color);

    bool m_active = false;
    bool m_dormant = false;
    QString m_name;
    QDateTime m_start;
    QDateTime m_end;
    bool m_strict = false;
    QString m_nextName;
    QDateTime m_nextStart;
    QString m_nextWhen;
    QColor m_nextColor;
    QTimer m_tick;
};

#endif // STASISDIAL_H
