#ifndef ADMINDEBUG_H
#define ADMINDEBUG_H

#include <QWidget>

namespace Ui {
class AdminDebug;
}

class AdminDebug : public QWidget
{
    Q_OBJECT

public:
    explicit AdminDebug(QWidget *parent = nullptr);
    ~AdminDebug();

private:
    Ui::AdminDebug *ui;

private slots:
    void SlotClickLink();
    void SlotClickCancel();
    void SlotClickBack();
    void SlotClickclose();
    void SlotClickopen();

signals:
    void signal_back_admindebug();

};

#endif // ADMINDEBUG_H
