#ifndef APPSHELF_H
#define APPSHELF_H

#include <QStringList>
#include <QWidget>

// полиця програм: іконка + назва; редагування (× і «+») або режим «сплять»
class AppShelf : public QWidget
{
    Q_OBJECT

public:
    explicit AppShelf(QWidget *parent = nullptr);

    void setApps(const QStringList &exes);
    QStringList apps() const { return m_apps; }

    void setEditable(bool editable);
    void setAsleep(bool asleep);  // знебарвлені іконки з місяцем-серпиком

    bool hasHeightForWidth() const override { return true; }
    int heightForWidth(int width) const override;
    QSize sizeHint() const override;

signals:
    void changed();

protected:
    void paintEvent(QPaintEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void leaveEvent(QEvent *event) override;

private:
    int columns(int width) const;
    QRect tileRect(int index) const;
    QRect removeRect(int index) const;
    int count() const;  // з урахуванням плитки «+»
    void addApps();

    QStringList m_apps;
    bool m_editable = true;
    bool m_asleep = false;
    int m_hover = -1;
    bool m_hoverRemove = false;
};

#endif // APPSHELF_H
