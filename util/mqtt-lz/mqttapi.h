#ifndef MQTTAPI_H
#define MQTTAPI_H

#include <QDir>  
#include <QFileInfo>  
#include <QNetworkAccessManager>  
#include <QNetworkReply>  
#include <QByteArray>  
#include <QImageWriter>  
#include <unistd.h>
#include <sys/reboot.h>
#include <iostream>
#include "sys/time.h"
#include <QBuffer>
#include <QCoreApplication>
#include <QEventLoop>
#include <QFile>
#include <QImage>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkConfigurationManager>
#include <QNetworkRequest>
#include <QObject>
#include <QProcess>
#include <QSslConfiguration>
#include <QTimer>
#include <QUrl>
#include <QFile>
#include <QThread>
#include <QDateTime>  
#include <QString>  
#include <QDebug>
#include <QImageReader>
#include  "setthingspart/systemset/setthingspart.h"
#include <rapidjson/document.h>
#include <rapidjson/prettywriter.h>
#include <rapidjson/stringbuffer.h>
#include <rapidjson/writer.h>
#include "AfterWorkWorker.h"
#include "autotime.h"
#include "iccidthread.h"
#include<QMutex>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
// #include <QCryptographicHash>
// #include <QAesEncryption> TODO未处理QAES加密库问题



#include "../mqtt/openssl/include/openssl/aes.h"
#include "../mqtt/openssl/include/openssl/evp.h"
#include "../mqtt/openssl/include/openssl/sha.h"
#include "../mqtt/openssl/include/openssl/md5.h"

#include <QCryptographicHash>


#include "giot_state_api.h"
#include "giot_sysdep_api.h"
#include "giot_mqtt_api.h"
#include "giot_dm_api.h"

#include "netcommunication.h"
#include "../sql/database.h"
#include "../setting/setting.h"

using namespace rapidjson;

#define specModel "F6"
#define versionCode "S202411TELPOAPP1000"
#define versionType 1


class MainWidget;
class MqttApi : public Abstractnetwork
{
    Q_OBJECT
public:

    explicit MqttApi(QObject *parent = nullptr);
    ~MqttApi();
    
    void setMainWidget(MainWidget* widget);
    void mqttConnect();
    void mqttDisconnect();
    void subscribeCmdTopic();
    int getpasstime();
    QString getCurrentTime();
    qint64 getCurrentTimeint();
    int downloadImg(QString imageHttp,QString imagePath);
    void AfterWorkQStringSlot(QString iccard);
    QString idcardcomparedb(const QStringList& nidcard);
    void handleType14020300(QJsonObject &payload, QString &type);
    void handleType14020400(QJsonObject &payload, QString &type);
    void handleType14000300(QJsonObject &payload, QString &type);
    void handleType12020400(QJsonObject &payload, QString &type);
    void handleType13020400(QJsonObject &payload, QString &type);
    void handleType11020400(QJsonObject &payload, QString &type);
    void handleType11000410(QJsonObject &payload, QString &type);
    void handleType13020300(QJsonObject &payload, QString &type);
    QString getDeviceSN();
    QString generateSignature(const QString&,const QString&);
    QJsonObject convertFaceInfoToJsonObject(const FACE_INFO_S &faceInfo);
    void dealmqttjson( QString jsonString, QString responseString,char *msg_id,int msg_id_len);
    bool parseJson(const QString &jsonString, QJsonObject &payload, QString &type, QString &uuid) ;
    void initfacesql();
    void checkAndDownloadImages(FACE_INFO_S face_info_array[], int size);
    int findfaceinfo(QString idcard);
    AfterWorkWorker* afterWorkWorker;//下班类=
    void facelistupdate();
    void staticdataupload();
    void fetchDeviceTriplet();
    QJsonObject FaceInfoToJsonObject(const FACE_INFO_S &faceInfo);
    QString convertImageToBase64(const QString& filePath);
    void *dm_handle = NULL;
    void *mqtt_handle = NULL;
    QTimer *after_work_timer;
    double after_sec = 3600;
    int faceRecogSwitch = 1;
    double authExpire = 0.5;
    QString iccid_m = "898602b9122380087362";   //测试用
    void AfterWorkPreSlot();
    void changeiccidupload(QString);

public slots:
    void GetThreadMsgSlot();                                    //打印线程号
    void AfterWorkSlot();
    void getfaceinfo(QString idcard,float score);  
    void IccidSlot(QString iccidstr);
private:
    QMap<QString, QDateTime> TimeMap; // 登记mqttapi类中打印记录
    QStringList workpeople;
    Autotime* autotime;
    Iccidthread* iccidthread;
    MainWidget* m_mainWidgetPtr;

signals:
    void dataReceived( QString jsonString, QString responseString,char *msg_id,int msg_id_len);
    void AddNewFacePhotoForVisitor(const QString path);
    void deleteFaceForVisitor(const QString idcard);
    void FaceParamSign(const int type,const int value);
    void workinfo(QString,qint64);

private slots:

    void getmsgLable(QString,qint64);

};

class MqttFactory1 : public AbstractFactory{
public:
    virtual Abstractnetwork* CreateRealproduct(){
        return new MqttApi();
    }
};

#endif  // MQTTAPI_H
