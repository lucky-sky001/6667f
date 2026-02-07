#ifndef PINGTHREAD_H
#define PINGTHREAD_H

#include <QProcess>
#include <QThread>

class PingThread : public QThread
{
    Q_OBJECT

private:
    QString cmd;
    QString curInterface;
    QStringList net_list;
    int ping_index;
    bool is_running = false;
    // QProcess *process;

public:
    PingThread();
    ~PingThread();
    bool setThread(QString interface, QString address=QString(""), int count=5);
    QString getCmdResult(const std::string &strCmd);                                


protected:
    void run();

signals:
    void SigPingFinished(QString , QString );

};

#endif // PINGTHREAD_H
