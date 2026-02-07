#include "iccidthread.h"
#include <QDebug>
#include <QThread>
#include <QDateTime>
#include <QMutexLocker>
#include <QFile>
#include <QImage>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <cstdlib> // for system()

extern QMap<QString, QDateTime> lastCheckInTimeMap;

Iccidthread::Iccidthread(QObject *parent)
    : QThread{parent}
{
    icmutex = new QMutex();
}

void Iccidthread::run()
{
    while (true)
    {
        QMutexLocker locker(icmutex);  // 确保线程安全

        QProcess *Process = new QProcess();
        QString nowiccid;
        Process->start("/userdata/atcmd /dev/ttyUSB1 115200 at+ciccid");
        Process->waitForFinished(5000);
        QString giccid = Process->readAllStandardOutput();
        if(giccid.contains("+ICCID")&&giccid.size()>4){
            QStringList qlist = giccid.split(":");//分割字符:
            if(qlist.size()>2){//效验是否存在两以上以防崩溃
                QStringList qlist1 = qlist[2].split("\r");//分割字符,
                if(qlist.size()>2){
                    qlist1[0].remove(QRegExp("\\s"));
                    nowiccid = qlist1[0];
                    if (nowiccid == iccidcardnum)
                    {
                        qDebug() << "same iccid no need to do"<<endl;
                        QThread::currentThread()->msleep(5000);  // 休眠1秒
                        continue;  // 跳过本次循环
                    }
                    iccidcardnum = nowiccid;
                    iccidchange(nowiccid);
                    
                }
            }
        }
        else{
            qDebug()<<"--------------------ICCID Thread Read ICCID Fail-------------------"<<endl;
        }

        locker.unlock();  // 释放锁
        QThread::currentThread()->msleep(5000);  // 休眠1秒
    }
}
void Iccidthread::iccidchange(QString iccid) {
    qDebug() << "Auto iccidchange function triggered. after person :"<<iccid;
    emit autoiccidsingals(iccid);
    // 在这里实现下班打卡的逻辑
    qDebug() << "Auto iccidchange emit finish";
}
QString Iccidthread::geticcidcard() {
    qDebug()<<"------------------------------------get iccidcad : ------------------------------------"<<iccidcardnum<<endl;
    return iccidcardnum;
}