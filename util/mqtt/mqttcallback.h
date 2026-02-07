#ifndef MQTTCALLBACK_H
#define MQTTCALLBACK_H

#include <QDateTime>
#include <QDebug>
#include <QObject>
#include <QString>

#include <string>
#include <thread>
#include <chrono>

#include <mqtt/async_client.h>

using namespace std;

/**
 * 请求动作的成功或失败的回调
 *
 * 本函数中用到的动作是 订阅主题
 */
class action_listener : public virtual mqtt::iaction_listener
{
public:
    action_listener(const string& name) : name_(name) {}

private:
    string name_;

    // 请求的动作失败
    void on_failure(const mqtt::token& tok) override;

    // 请求的动作成功
    void on_success(const mqtt::token& tok) override;
};

/*****************************************************************************/

/**
 * 客户端连接的本地回调和监听类
 *
 * 本类主要用于接收 Message，但是同时也可以监控与服务器的连接情况。
 *
 * 如果连接丢失，会尝试恢复连接并重新订阅主题
 */
class callback : public QObject,
                 public virtual mqtt::callback,
                 public virtual mqtt::iaction_listener
{
    Q_OBJECT

public:
    callback(mqtt::async_client& cli, mqtt::connect_options& connOpts)
                : cli_(cli), connOpts_(connOpts) {}

private:
    // MQTT 客户端
    mqtt::async_client& cli_;
    // 重连时用到的连接配置
    mqtt::connect_options& connOpts_;

    // 重新连接 MQTT 服务器
    void reconnect();

    // 重连失败
    void on_failure(const mqtt::token& tok) override;

    // 连接/重连成功
    // 连接成功时，on_success() 或 connected() 都会被调用
    void on_success(const mqtt::token& tok) override {}

    // 连接/重连成功
    void connected(const string& cause) override;

    /**
     * 连接丢失，即异常掉线
     * 本函数会重置重连操作，并进行重连
     */
    void connection_lost(const string& cause) override;

    // 接收到服务端的 Message 时的 回调(diao)
    void message_arrived(mqtt::const_message_ptr msg) override;

    // Message 发送完成，且确认报文都收到后的 回调(diao)
    void delivery_complete(mqtt::delivery_token_ptr token) override {}

signals:
    void cbConnected();
    void cdMessageArrived(QString, QString);
};

#endif // MQTTCALLBACK_H
