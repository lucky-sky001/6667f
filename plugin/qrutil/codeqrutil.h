#ifndef CODEQRUTIL_H
#define CODEQRUTIL_H

#include <QObject>
#include <QTimer>
#include <QThread>

//#include "../../../libpcsc/winscard.h"
#include <QtSerialPort/QSerialPort>
#include <QtSerialPort/QSerialPortInfo>
#include <QDebug>
#include "qrcommunication.h"
#include <QJsonArray> 
#include <QJsonDocument> 
#include <QJsonObject>
	
//#define OPENDEBUG

class codeQRutil : public AbstractQR
{
    Q_OBJECT
public:
    explicit codeQRutil(QObject *parent = nullptr, int qrinterval=1000);
    ~codeQRutil();

signals:
    void sendQRcode(const QString str, int, int,int);
    void sendqrcodeInfo(QJsonDocument);

public slots:
    void GetThreadMsgSlot();        //打印线程号

private slots:
	void readSerialData();//接收串口数据槽
	
private:
    QSerialPort *serial;
    void convertStringToHex(const QString &str, QByteArray &byteData);
    char convertCharToHex(char ch);
    int64_t currentTimeStamp();
    std::chrono::steady_clock::time_point lastqrRecognizeTime;  // 识别时间
    QString exstr;
    int readcardinterval = 1000;
};

class codeQRFactory : public AbstractQRFactory{
public:
    virtual AbstractQR* CreateRealproduct(QObject *parent = nullptr, int qrinterval=1000){
        return new codeQRutil(parent, qrinterval);
    }
};
#endif // CODEQRUTIL_H
