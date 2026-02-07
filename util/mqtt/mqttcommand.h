#ifndef MQTTCOMMAND_H
#define MQTTCOMMAND_H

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
#include <QThread>

#include <rapidjson/document.h>
#include <rapidjson/prettywriter.h>
#include <rapidjson/stringbuffer.h>
#include <rapidjson/writer.h>

#include<QMutex>

#include "mqtt/async_client.h"
#include "mqttcallback.h"

#include "netcommunication.h"

using namespace rapidjson;

class MqttCommand : public Abstractnetwork
{
    Q_OBJECT
public:

    explicit MqttCommand(QObject *parent = nullptr);
    ~MqttCommand();

    void mqttConnect();
    void mqttDisconnect();

public slots:
    void GetThreadMsgSlot();                                    //打印线程号

private:
    mqtt::async_client *m_client;  // MQTT 客户端，用于连接到 MQTT 服务器
    mqtt::connect_options *connOpts;  // 控制客户端以什么方式连接到 MQTT 服务器
    callback *cb;  // 回调函数，响应异步事件
    // action_listener *subscribeListener;  // Action 监听器，监听订阅主题的结果
    void mqttPlatConnect();
    void mqttSetHostAndPort(QString, QString, bool);  // 设置 MQTT 服务器主机名和端口
    void mqttSetUsernameAndPassword(QString, QString);  // 设置 MQTT 的用户名和密码
    void setConnectOptions();  // 配置连接选项
    void mqttPublish(QString, QByteArray);
    void getSendJson(StringBuffer &replySetDeviceConfigJsonBuffer, int param1, QByteArray param2, int64_t param3);
    QString getCmdTopic(QString, QString);  // 组合相应主题(topic)的方法


signals:
  

private slots:
    /**
     * @brief 建立连接后，调用该函数:
     *        1 订阅 "平台指令下发" 主题.
     *        2 上报设备上线消息.
     */
    void subscribeCmdTopic();

    /**
     * @brief 接收到 Message 后，处理 Message，
     *        处理平台下发的指令
     */
    void mqttProcessMessageFromPlatform(QString, QString);

};

class MqttFactory : public AbstractFactory{
public:
    virtual Abstractnetwork* CreateRealproduct(){
        return new MqttCommand();
    }
};

#endif  // MQTTCOMMAND_H
