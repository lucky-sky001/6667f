/************************************************************************
 * 文件名称：rs485manage.h rs485manage.cpp rs485manage.ui
 * 依赖  库：librs485.so
 * 模块功能：rs485模块读取与显示功能
 * **********************************************************************/
#ifndef RS485_H
#define RS485_H

#include <iostream>
#include <QThread>
#include <QDebug>

using namespace std;

extern "C"
{
    #include <sys/types.h>
    #include <sys/stat.h>
    #include <fcntl.h>
    #include <sys/ioctl.h>
    #include <unistd.h>
    #include <sys/select.h>
    #include <time.h>
    #include <stdio.h>
    #include <stdlib.h>
    #include <string.h>
    #include <semaphore.h>
    #include <sys/prctl.h>
    #include <termios.h>
}

#include "rs485_global.h"

enum class RS485_Status{RECIVE,SEND};

class RS485_EXPORT RS485 : public QThread
{
    Q_OBJECT
public:
    RS485();
    ~RS485();

/************************************************************************
 * 名称：rs485_init
 * 功能：初始化
 * 参数：int baudrate - 波特率
 * 返回：成功（0）,失败（-1）
 * **********************************************************************/
    int rs485_init(int baudrate);

/************************************************************************
 * 名称：rs485_receive
 * 功能：485数据接收
 * 参数：char* receive_buf -> 存放数据的buf地址
 * 返回：成功（读取到的字节数）,失败（-1）
 * **********************************************************************/
    int rs485_receive(char* receive_buf);

/************************************************************************
 * 名称：rs485_sent
 * 功能：485数据发送
 * 参数：const QByteArray buf - 待发送的字节流
 * 返回：成功（已经发送的字节数）,失败（-1）
 * **********************************************************************/
    int rs485_sent(const QByteArray buf);

    void rs485_close();

/************************************************************************
 * 名称：SwitchMode
 * 功能：切换发送/接收模式
 * 参数：RS485_Status status - 切换的目标模式
 * 返回：成功（0）,失败（-1）
 * **********************************************************************/
    int SwitchMode(RS485_Status status);

protected:
    void run()override;

signals:
/************************************************************************
 * 名    称：ResultSign
 * 功    能：返回485接收到的数据
 * 传出参数：QByteArray - 数据流
 * **********************************************************************/
    void ResultSign(const QByteArray);

private:
    int rs485_io_init(const char *tty_filepath,const char *io_filepath,int baudrate);

    int rs485_tty_fd;                                   //device fd
    int rs485_io_fd;
    bool is_recive;
    int rs485is_open;
};

#endif // RS485_H
