#ifndef ELEMENTS_H
#define ELEMENTS_H

#include <QAbstractButton>
#include <QFrame>
#include <QPushButton>
#include <QTimer>
#include <QVariantAnimation>
#include <QWidget>

class QLabel;
class QPushButton;

// дрібні будівельні блоки інтерфейсу в стилі «нічний вінтаж»

// картка: напівпрозоре тло, тонка рамка, у кутах — золоті засічки
class Card : public QFrame
{
    Q_OBJECT

public:
    explicit Card(QWidget *parent = nullptr);
    void setCornerMarks(bool on) { m_marks = on; update(); }

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    bool m_marks = true;
};

// горизонтальний розділювач: лінія — ромб — лінія
class Ornament : public QWidget
{
    Q_OBJECT

public:
    explicit Ornament(QWidget *parent = nullptr);
    QSize sizeHint() const override { return { 120, 14 }; }

protected:
    void paintEvent(QPaintEvent *event) override;
};

// заголовок розділу: «CHAPTER II», назва, підпис
class PageHeader : public QWidget
{
    Q_OBJECT

public:
    PageHeader(int number, const QString &title, const QString &subtitle, QWidget *parent = nullptr);
    void setSubtitle(const QString &text);
    void addAction(QWidget *widget);  // кнопки праворуч

private:
    QLabel *m_subtitle;
    class QHBoxLayout *m_actions;
};

// рядок «Назва ........ значення», як у старовинному змісті
class LedgerRow : public QWidget
{
    Q_OBJECT

public:
    explicit LedgerRow(const QString &label, const QString &value = {}, QWidget *parent = nullptr);
    void setLabel(const QString &label);
    void setValue(const QString &value);
    QSize sizeHint() const override;
    QSize minimumSizeHint() const override { return { 160, sizeHint().height() }; }

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QString m_label;
    QString m_value;
};

// перемикач-місяць: новий місяць — вимкнено, повний — увімкнено, між ними фази
class Toggle : public QAbstractButton
{
    Q_OBJECT

public:
    explicit Toggle(const QString &text, QWidget *parent = nullptr);
    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;
    void enterEvent(QEnterEvent *event) override;
    void leaveEvent(QEvent *event) override;

private:
    bool m_hover = false;
    qreal m_phase = 0;  // 0 — новий, 1 — повний
    QVariantAnimation m_anim;
};

// кнопка-текст: лінія під текстом; у головної — стрілка і зірка на кінці лінії
class LinkButton : public QPushButton
{
    Q_OBJECT

public:
    LinkButton(const QString &text, const QString &variant, QWidget *parent = nullptr);
    QSize sizeHint() const override;
    QSize minimumSizeHint() const override { return sizeHint(); }

protected:
    void paintEvent(QPaintEvent *event) override;
    void enterEvent(QEnterEvent *event) override;
    void leaveEvent(QEvent *event) override;

private:
    QString m_variant;
    qreal m_hover = 0;  // 0..1, анімоване
    QVariantAnimation m_anim;
};

// варіант вибору на спільній тонкій лінії: вибраний — світла лінія під ним і зірка над ним
class ChipButton : public QPushButton
{
    Q_OBJECT

public:
    ChipButton(const QString &text, bool compact, QWidget *parent = nullptr);
    QSize sizeHint() const override;
    QSize minimumSizeHint() const override { return sizeHint(); }

protected:
    void paintEvent(QPaintEvent *event) override;
    void enterEvent(QEnterEvent *event) override;
    void leaveEvent(QEvent *event) override;

private:
    bool m_compact;
    bool m_hover = false;
};

// короткі повідомлення внизу вікна
class Toast : public QWidget
{
    Q_OBJECT

public:
    explicit Toast(QWidget *parent);
    void show(const QString &text, bool error);

protected:
    void paintEvent(QPaintEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void reposition();

    QString m_text;
    bool m_error = false;
    QTimer m_hideTimer;
};

// абзац із буквицею на три рядки, як на початку розділу книги
class DropCap : public QWidget
{
    Q_OBJECT

public:
    explicit DropCap(const QString &text = {}, QWidget *parent = nullptr);
    void setText(const QString &text);
    QSize sizeHint() const override;
    bool hasHeightForWidth() const override { return true; }
    int heightForWidth(int w) const override;

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    int layoutText(QPainter *p, int width) const;
    QString m_text;
};

QPushButton *makeButton(const QString &text, const QString &variant = {}, QWidget *parent = nullptr);

#endif // ELEMENTS_H
