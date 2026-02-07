#ifndef AFTERWORKWORKER_H
#define AFTERWORKWORKER_H

#include <QThread>
#include <QObject>
#include <QMutex>
#include <QMap>
#include <QDateTime>

class AfterWorkWorker : public QThread
{
    Q_OBJECT
public:
    explicit AfterWorkWorker(QObject *parent = nullptr);
    void run() override;
     // 记录每个人脸的最近打卡时间
    int getpasstime();
    void afterword(QString);//上班平台处理函数
    void control_relay(int value);
    int execmd(char* cmd,char* result);

signals:
    void afterworksingals(QString);
    void remainingTimeChanged(QString,qint64);

public slots:

private:
    QMutex* afmutex;
};

#endif // AFTERWORKWORKER_H