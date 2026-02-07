#include "autotime.h"
#include <QDebug>
#include <QThread>
#include <QDateTime>
#include <QMutexLocker>
#include <QFile>
#include <QImage>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <cstdlib> // for system()

extern QMap<QString, QDateTime> lastCheckInTimeMap;

Autotime::Autotime(QObject *parent)
    : QThread{parent}
{
    afmutex = new QMutex();
}

void Autotime::run()
{
    while (true)
    {
        QMutexLocker locker(afmutex);
        if (lastCheckInTimeMap.isEmpty())
        {
            locker.unlock();
            QThread::currentThread()->msleep(1000); 
            continue;
        }
        QMapIterator<QString, QDateTime> i(lastCheckInTimeMap);
        while (i.hasNext())
        {
            i.next();
            QString personId = i.key();
            QDateTime now = QDateTime::currentDateTime();
            QTime nowTime = now.time();
            qDebug() << "--------------AutoTime Working-------------";
            if (nowTime.hour() == 23 && nowTime.minute() == 59 && nowTime.second() >= 58)
            {
                // 触发下班打卡事件
                afterword(personId);  // 假设传递一个特殊标识符 "all" 表示触发所有人员的下班打卡
                lastCheckInTimeMap.clear();  // 清空所有打卡记录
                qDebug() << "Triggered afterword event for all at 23:59:58";
            }
        }
        locker.unlock();  // 释放锁
        QThread::currentThread()->msleep(1000);  // 休眠1秒
    }
}
void Autotime::afterword(QString persionid) {
    qDebug() << "Auto After work function triggered. after person :"<<persionid;
    emit autoafterworksingals(persionid);
    // 在这里实现下班打卡的逻辑
    qDebug() << "Auto After work emit finish";
}