/************************************************************************
 * 文件名称：idcard.h idcard.cpp idcard.ui
 * 依赖  库：libusb.so libwlt2019.so libreadcard1.0.0.so
 * 模块功能：二代证模块读取与显示功能
 * **********************************************************************/
#ifndef IDCARD_H
#define IDCARD_H

#include <QWidget>
#include "read_id.h"
#include <QTimer>
#include <QPainter>
#include <QImage>
#include <QStyleOption>
#include <QDebug>
#include <chrono>
#include <QJsonArray> 
#include <QJsonDocument> 
#include <QJsonObject>
#include <QThread>


#include "nfccommunication.h"

//#define FINGER_DEBUG

extern "C"{
#include <sys/time.h>
}

class IdCard : public AbstractNFC
{
    Q_OBJECT

public:
    explicit IdCard(int cardinterval);
    ~IdCard();
    void SetStatus(const bool is_open);                     //设置是否开启二代证模块的读取
    void clear();                                           //清空显示
    void Setcardinterval(int cardinterval);

public slots:
    void GetThreadMsgSlot();        //打印线程号

private slots:
    void ID_read();

private:
    QTimer *idcardtimer;

    unsigned char uid_buf[30];
    unsigned char id_buf[36];
    QByteArray id_save ;
    unsigned char name_buf[30];
    unsigned char sex_buf[20];
    unsigned char nation_buf[20];
    unsigned char birthday_buf[16];
    unsigned char iss_buf[30];
    unsigned char begin_buf[16];
    unsigned char end_buf[16];
    unsigned char bmp_save[38556];
    unsigned char finger1_buf[512];
    unsigned char finger2_buf[512];
    // QImage* img;
    unsigned char address_buf[90];
    bool id_is_open;                                //功能开关标志
    std::chrono::steady_clock::time_point lastRecognizeTime;  // 识别时间
    int readcardinterval = 2;
    QString m_lockAddress(QString lockAddress);

protected:
    // void paintEvent(QPaintEvent *);
signals:
    void sendidcardInfo(QJsonDocument);
};

class idCardFactory : public AbstractNFCFactory{
public:
    virtual AbstractNFC* CreatenfcRealproduct(int cardinterval){
        return new IdCard(cardinterval);
    }
};

#endif // IDCARD_H
