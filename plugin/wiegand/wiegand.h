/************************************************************************
 * 文件名称：wiegand.h wiegand.cpp
 * 模块功能：韦根的收发功能
 * **********************************************************************/
#ifndef WIEGAND_H
#define WIEGAND_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <poll.h>
#include <linux/input.h>
#include <QThread>
#include <QObject>

class Wiegand :public QThread
{
    Q_OBJECT

public:
    Wiegand();
    ~Wiegand();
    void StartRecive();
    void StopRecive();

/************************************************************************
 * 名称：send_wg26
 * 功能：韦根26发送
 * 参数：int data - 发送的卡号数据
 * 返回：成功（0）,打开失败（-2）,发送失败（-1）
 * **********************************************************************/      
    int send_wg26(const int data);

/************************************************************************
 * 名称：send_wg34
 * 功能：韦根34发送
 * 参数：int data - 发送的卡号数据
 * 返回：成功（0）,打开失败（-2）,发送失败（-1）
 * **********************************************************************/      
    int send_wg34(const int data);
    
signals:
/************************************************************************
 * 名    称：ReadWdResultSign
 * 功    能：返回韦根接收到的数据
 * 传出参数：QString - 数据字符串
 * **********************************************************************/  
    void ReadWdResultSign(QString);

protected:
    void run() override;

private:
    int weigen_read();

    bool is_start_recive;
    int fd_read;
    int fd_event;
    QString result_s;
};

#endif // WIEGAND_H
