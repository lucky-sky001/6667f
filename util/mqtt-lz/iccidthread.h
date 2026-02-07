#ifndef ICCIDTHREAD_H
#define ICCIDTHREAD_H

#include <QThread>
#include <QObject>
#include <QMutex>
#include <QMap>
#include <QDateTime>

class Iccidthread : public QThread
{
    Q_OBJECT
public:
    Iccidthread(QObject *parent = nullptr);
    void run() override;
    void iccidchange(QString);//发生变化处理函数
    QString geticcidcard();//发生变化处理函数

signals:
    void autoiccidsingals(QString);

public slots:

private:
    QMutex* icmutex;
    QString iccidcardnum;
    
};

#endif // AFTERWORKWORKER_H