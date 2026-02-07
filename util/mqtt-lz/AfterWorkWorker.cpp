#include "AfterWorkWorker.h"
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

QMap<QString, QDateTime> lastCheckInTimeMap;

AfterWorkWorker::AfterWorkWorker(QObject *parent)
    : QThread{parent}
{
    afmutex = new QMutex();
    
    
}
int AfterWorkWorker::getpasstime(){
    // 读取文件中的现有配置
    QFile file("/userdata/faceconfig.json");
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qWarning("Cannot open file for reading.");
        return;
    }

    QTextStream in(&file);
    QString content = in.readAll();
    file.close();

    QJsonParseError parseError;
    QJsonDocument jsonDoc = QJsonDocument::fromJson(content.toUtf8(), &parseError);

    if (parseError.error != QJsonParseError::NoError) {
        qWarning() << "JSON parse error:" << parseError.errorString();
        return;
    }

    if (!jsonDoc.isObject()) {
        qWarning() << "JSON document is not an object";
        return;
    }

    QJsonObject existingConfig = jsonDoc.object();
    double authExpire = existingConfig["authExpire"].toDouble();
    int CHECK_IN_INTERVAL = static_cast<int>(authExpire * 60);// 打卡间隔时间（1小时，单位：秒）
    
    return CHECK_IN_INTERVAL;
}

int AfterWorkWorker::execmd(char* cmd,char* result) {
    char buffer[128];                         //定义缓冲区                        
    FILE* pipe = popen(cmd, "r");            //打开管道，并执行命令 
    if (!pipe)
          return 0;                      //返回0表示运行失败 
        
    while(!feof(pipe)) {
    if(fgets(buffer, 128, pipe)){             //将管道输出到result中 
            strcat(result,buffer);
        }
    }
    pclose(pipe);                            //关闭管道 
    return 1;                                 //返回1表示运行成功 
}

void AfterWorkWorker::control_relay(int value)                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                       
{
    char result[1024];
    if(value == 1)
    {
        execmd("echo 1 > /sys/class/gpio-ctrl/relay_con/enable",result);
    }
    else if(value == 0)
    {
        execmd("echo 0 > /sys/class/gpio-ctrl/relay_con/enable",result);
    }


}
void AfterWorkWorker::run()
{
    while (true)
    {
        int CHECK_IN_INTERVAL = getpasstime(); // 假设这个函数是有效的
        // 检查 QMap 是否为空
        if (lastCheckInTimeMap.isEmpty())
        {
            emit remainingTimeChanged("未认证或已打卡下班",-1);
            QThread::currentThread()->msleep(1000);  // 休眠1秒
            qDebug() << "QMAP is empty skip this time "<<lastCheckInTimeMap.size()<<"QMAP address : "<<&lastCheckInTimeMap;
            continue;  // 跳过本次循环
        }
        // 检查是否超过认证有效期
        QDateTime now = QDateTime::currentDateTime();
        QMapIterator<QString, QDateTime> i(lastCheckInTimeMap);
        QString msgqst;
        while (i.hasNext())
        {
            i.next();
            QString personId = i.key();
            QDateTime lastCheckInTime = i.value();
            qint64 secondsSinceLastCheckIn = lastCheckInTime.secsTo(now);
            qint64 remainingSeconds = CHECK_IN_INTERVAL - secondsSinceLastCheckIn;
            msgqst = msgqst + "已打卡上班 "+personId+" "+QString::number(remainingSeconds)+"\n";
            qDebug() << "personId:" << personId << " remainingSeconds:" << remainingSeconds;
            if (secondsSinceLastCheckIn >= CHECK_IN_INTERVAL)
            {
                // 触发下班打卡事件
                afterword(personId);
                // 清除对应的打卡记录
                lastCheckInTimeMap.remove(i.key());
            }
            else if (secondsSinceLastCheckIn >= (CHECK_IN_INTERVAL - 300) && secondsSinceLastCheckIn % 60 == 0)
            {
                // 每分钟播放一次警告声音
                qDebug() << "timeout warning after ";
                system("aplay /userdata/ringtone/warning.wav");  // 替换为你的 WAV 文件路径
            }
        }
        // 释放锁后休眠1秒，避免锁占用时间过长
        emit remainingTimeChanged(msgqst,0);
        QThread::currentThread()->msleep(1000);
    }
}
void AfterWorkWorker::afterword(QString persionid) {
    qDebug() << "After work function triggered. after person :"<<persionid;
    control_relay(0);
    emit afterworksingals(persionid);
    // 在这里实现下班打卡的逻辑
    qDebug() << "After work emit finish";
}
