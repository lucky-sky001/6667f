#include "watchdog.h"

Watchdog::Watchdog(QObject *parent) : QObject(parent)
{
    last_time = QDateTime::currentDateTime();

    timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, &Watchdog::TimerOutSlot);
    timer->start(1000*3);
}

void Watchdog::RebootApp()
{
    char cmd[100];
    strcpy(cmd,"killall -9 faceapp");
    system(cmd);
}

void Watchdog::GetThreadMsgSlot()
{
    qDebug() << this <<"thread_address="<< QThread::currentThread() <<"thread_id="<< QThread::currentThreadId();
}

void Watchdog::TimerOutSlot()
{
    QDateTime now_time = QDateTime::currentDateTime();
    if(last_time.secsTo(now_time) > WATCHDOGTIME && last_time.secsTo(now_time) < 60)
    {
        // printf("Watchdog cat the main thread had stuck\n");
        // qDebug() << "Watchdog cat the main thread had stuck";
        printf("Watchdog ask to reboot: the main thread had stuck\n");
        qDebug() << "Watchdog ask to reboot: the main thread had stuck" ;
        qDebug() << "last time:" << last_time << "now:" << now_time;
        RebootApp();
    }
}
void Watchdog::FeedDog(QDateTime & ad_time)
{
    last_time = ad_time;
}
