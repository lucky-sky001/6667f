#ifndef WATCHDOG_H
#define WATCHDOG_H

#include <QObject>
#include <QTimer>
#include <QDateTime>
#include <QThread>
#include <QDebug>
#include <stdio.h>
#include "setting/network.h"
	
#define WATCHDOGTIME 10    //单位：秒	

class Watchdog : public QObject
{
    Q_OBJECT
public:
    explicit Watchdog(QObject *parent = nullptr);
    void FeedDog(QDateTime & ad_time);
    void SetCameraDog();

public slots:
    void GetThreadMsgSlot();        //打印线程号

private slots:
    void TimerOutSlot();

private:
    void RebootApp();

    QTimer *timer;
    QDateTime last_time;
    int fps;
};

#endif // WATCHDOG_H
