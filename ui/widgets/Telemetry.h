#ifndef TELEMETRY_H
#define TELEMETRY_H

#include <QDateTime>
#include <QTimer>
#include <QWidget>

// деталі сесії: три великі показники й орбітальна шкала часу від початку до кінця
class SessionTelemetry : public QWidget
{
    Q_OBJECT

public:
    explicit SessionTelemetry(QWidget *parent = nullptr);

    void setSession(int sites, int apps, const QDateTime &start, const QDateTime &end, const QString &openedBy,
                    bool strict);
    QSize sizeHint() const override { return { 460, 190 }; }

protected:
    void paintEvent(QPaintEvent *event) override;
    void showEvent(QShowEvent *event) override;
    void hideEvent(QHideEvent *event) override;

private:
    int m_sites = 0;
    int m_apps = 0;
    QDateTime m_start;
    QDateTime m_end;
    QString m_openedBy;
    bool m_strict = false;
    QTimer m_tick;
};

// наступна сесія за розкладом: «планета» середовища, назва, коли
class NextUp : public QWidget
{
    Q_OBJECT

public:
    explicit NextUp(QWidget *parent = nullptr);

    void setNext(const QString &name, const QString &when, int profileId);
    void setNone();
    QSize sizeHint() const override { return { 360, 32 }; }

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QString m_name;
    QString m_when;
    int m_profileId = -1;
};

#endif // TELEMETRY_H
