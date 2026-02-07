#ifndef SETTHINGSPART_H
#define SETTHINGSPART_H

#include <QObject>
#include <QSerialPort>
#include <QTimer>
#include <QMutex>
#include <QEventLoop>
#include <QProcess>


class Setthingspart : public QObject
{
    Q_OBJECT

public:
    
    static Setthingspart& getInstance();

    QString getSN();                        //获取SN
	QString getSystemVersion();             //获取固件版本
    void setVolume(int);                    //设置音量  0-100
    void setBrightness(int);                //亮度      0-100
    void setLedBrightness(int);             //补光灯
    int getVolume();                        //获取音量
    int getBrightness();                    //获取亮度
    int getLedBrightness();                 //获取补光灯亮度

    QString getIMEI();                      //获取IMEI
    void resetFourG(void);                  //重启4G模块
    int getItude(QString &longitude, QString &latitude);         //获取经纬度
    int getCSQ();                            //获取信号强度
    QString getICCID();           //获取iccid



public slots:
    
private slots:

protected:

protected slots:

signals:

private:
    Setthingspart();
    ~Setthingspart();
    static Setthingspart _instance;
    QProcess *process_volume;
    QSerialPort *fourG_serial;
    char index4G;
    char fourGBO;
    int volume;
    void checkFourG(QString cmd);
};

#endif
