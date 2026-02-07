#ifndef AUTOTIME_H
#define AUTOTIME_H

#include <QThread>
#include <QObject>
#include <QMutex>
#include <QMap>
#include <QDateTime>

class Autotime : public QThread
{
    Q_OBJECT
public:
    Autotime(QObject *parent = nullptr);
    void run() override;
    void afterword(QString);//下班平台处理函数

signals:
    void autoafterworksingals(QString);

public slots:

private:
    QMutex* afmutex;
};

#endif // AFTERWORKWORKER_H