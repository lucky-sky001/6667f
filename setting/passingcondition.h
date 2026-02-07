#ifndef PASSINGCONDITION_H
#define PASSINGCONDITION_H

#include <QWidget>
#include <QTimer>
#include <QSerialPort>
#include "setthingspart/systemset/setthingspart.h"

namespace Ui {
class PassingCondition;
}

class PassingCondition : public QWidget
{
    Q_OBJECT

public:
    explicit PassingCondition(QWidget *parent = nullptr);
    ~PassingCondition();

public slots:


private slots:
    void on_btn_back_clicked(); 
    void SlotupdateCLBS();

private:
    Ui::PassingCondition *ui;
    QTimer *timer;
    QString jingdu;
    QString weidu;
signals:
    void signal_back_passingcondition();
};

#endif // PASSINGCONDITION_H
