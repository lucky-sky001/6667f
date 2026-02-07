#ifndef PCSCUTIL_H
#define PCSCUTIL_H

#include <QObject>
#include <QTimer>
#include <QThread>

//#include "../../../libpcsc/winscard.h"
#include <QtSerialPort/QSerialPort>
#include <QtSerialPort/QSerialPortInfo>
#include <QDebug>
#include <QJsonArray> 
#include <QJsonDocument> 
#include <QJsonObject>

#include "nfccommunication.h"
	
//#define OPENDEBUG

class Pcscutil : public AbstractNFC
{
    Q_OBJECT
public:
    explicit Pcscutil(int cardinterval);
    ~Pcscutil();
    void SetStatus(const bool is_open)                     //设置是否开启二代证模块的读取
    {
        qDebug()<< "real AbstractNFC SetStatus run!" ;
    }
    void clear();                                           //清空显示
    void Setcardinterval(int cardinterval);
	
signals:
    void NFCCardIdSign(const QString id,const int cardType);
    void NFCVisionSign(int);
    void sendidcardInfo(QJsonDocument);

public slots:
    void GetThreadMsgSlot();        //打印线程号

private slots:
    void AskNFCVersionSlot();
    void ReadNFCCardSlot();
	void readSerialData();//接收串口数据槽
	// void m_timer_Start(void);
	
private:
    int readNfcCard(char *superSimCardNum,int *cardType);//读取NFC卡号
    void sleepMs(int sleepTimeMs);//休眠（毫秒）
	bool receiveComplete;//一条报文的回复是否接收完成
	void waitSerailFinish(int timeOutMs); //超时控制函数
    QString m_lockAddress(QString lockAddress);

    void Analysis();                    //NFC版本号解析
    QTimer *timer;
    QTimer *ask_version_timer;
    QSerialPort *serial;
    QByteArray rx_data;              //数据缓存池
    QString bufferData;//缓冲区数据 
	QTimer *m_timer;		//ZLX
    std::chrono::steady_clock::time_point lastRecognizeTime;  // 识别时间
    int readcardinterval = 2;
    QString id_save;
};

class icCardFactory : public AbstractNFCFactory{
public:
    virtual AbstractNFC* CreatenfcRealproduct(int cardinterval){
        return new Pcscutil(cardinterval);
    }
};
#endif // PCSCUTIL_H
