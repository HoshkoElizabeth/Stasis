#ifndef APPPICKERDIALOG_H
#define APPPICKERDIALOG_H

#include <QDialog>
#include <QStringList>

class QLineEdit;
class QListWidget;
class QPushButton;

// вибір програм: запущені й установлені, пошук, вибір .exe вручну
class AppPickerDialog : public QDialog
{
    Q_OBJECT

public:
    explicit AppPickerDialog(const QStringList &alreadyAdded, QWidget *parent = nullptr);

    QStringList selected() const { return m_selected; }

protected:
    void paintEvent(QPaintEvent *event) override;
    void showEvent(QShowEvent *event) override;

private:
    void populate();
    void browse();
    void accept() override;

    QStringList m_existing;
    QStringList m_selected;
    QLineEdit *m_search;
    QListWidget *m_list;
    QPushButton *m_add;
};

#endif // APPPICKERDIALOG_H
