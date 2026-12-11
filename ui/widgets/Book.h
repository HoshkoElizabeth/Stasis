#ifndef BOOK_H
#define BOOK_H

#include <QPointF>
#include <QStringList>
#include <QVariantAnimation>
#include <QWidget>

class QStackedWidget;
class QVBoxLayout;

// сторінка розділу: дві колонки з повітрям між ними, без рамок
class Spread : public QWidget
{
    Q_OBJECT

public:
    Spread(int chapter, const QString &title, QWidget *parent = nullptr);

    QVBoxLayout *left() const { return m_left; }
    QVBoxLayout *right() const { return m_right; }
    void setStretch(int left, int right);

private:
    class QHBoxLayout *m_columns;
    QVBoxLayout *m_left;
    QVBoxLayout *m_right;
};

// вікно: зоряне небо, навігація-сузір'я ліворуч, сторінки праворуч
class Desk : public QWidget
{
    Q_OBJECT

public:
    explicit Desk(QWidget *parent = nullptr);

    QStackedWidget *stack() const { return m_stack; }
    void setCurrent(int index);
    void setTabsEnabled(bool enabled);
    void setOnline(bool online);
    // name порожнє — сесії немає; progress < 0 — без обмеження часу
    void setSession(const QString &name, const QString &time, qreal progress, bool strict);

signals:
    void navigate(int index);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void leaveEvent(QEvent *event) override;

private:
    QPointF starPos(int index) const;
    QRectF hitRect(int index) const;
    int itemAt(const QPoint &pos) const;
    QPointF cometPos(qreal t) const;

    QStackedWidget *m_stack;
    QStringList m_items;
    int m_current = 0;
    int m_previous = 0;
    int m_hover = -1;
    bool m_enabled = false;
    bool m_online = false;
    QString m_session;
    QString m_sessionTime;
    qreal m_sessionProgress = -1;
    bool m_sessionStrict = false;
    QVariantAnimation m_comet;
};

#endif // BOOK_H
