//
// Created by zhonglx210311 on 2021/12/23.
//

#ifndef _DOORKEY_H
#define _DOORKEY_H

#include <QProcess>
#include <QThread>
#include <QTimer>
#include <QDateTime>
#include <QThread>
#include <QDebug>
#include <stdio.h>
#include <QRunnable>


class DoorKey : public QThread
{
    Q_OBJECT

public:
    explicit DoorKey();
    ~DoorKey();
protected:
    void run();
signals:
    void doorKey_SendOpenDoor();
};


#endif //_DOORKEY_H
