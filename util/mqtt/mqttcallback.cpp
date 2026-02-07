#include "mqttcallback.h"

/**
 * 请求的动作失败
 */
void action_listener::on_failure(const mqtt::token& tok)
{
    qDebug() << QString::fromStdString(name_) << "action failure!";
}

/**
 * 请求的动作成功
 */
void action_listener::on_success(const mqtt::token& tok)
{
    qDebug() << QString::fromStdString(name_) << "action success!";
}

/*****************************************************************************/

/* class callback */

/**
 * 重新连接 MQTT 服务器
 */
void callback::reconnect()
{
    qDebug() << "start to reconnect!";
    std::this_thread::sleep_for(std::chrono::milliseconds(2500));
    try {
        cli_.connect(connOpts_, nullptr, *this);
    } catch (const mqtt::exception& exc) {
        qDebug() << "Error: " << exc.what();
        exit(1);
    }
}

/**
 * 重连失败
 */
void callback::on_failure(const mqtt::token& tok)
{
//    qDebug() << "Connection attempt failed";
//
//    reconnect();
}

/**
 * 连接/重连成功
 */
void callback::connected(const string& cause)
{
    qDebug() << "Connection success";

    qDebug() << "current time :" << QDateTime::currentDateTime().toString("yyyy-MM-dd") << QDateTime::currentDateTime().toString("hh:mm:ss.zzz");

    emit cbConnected();
}

/**
 * 连接丢失，即异常掉线
 *
 * 本函数会重置重连操作，并进行重连
 */
void callback::connection_lost(const string& cause)
{
//    qDebug() << "Connection lost";
//    if (!cause.empty())
//        qDebug() << "\tcause: " << QString::fromStdString(cause);
//
//    qDebug() << "Reconnecting...";
//    reconnect();
}

/**
 * 接收到 Message 时的回调
 */
void callback::message_arrived(mqtt::const_message_ptr msg)
{
    // 平台下发的消息的主题
    QString *messageTopic = new QString(QString::fromStdString(msg->get_topic()));
    // 平台下发的消息
    QString *message = new QString(QString::fromStdString(msg->to_string()));

    qDebug() << "Message arrived!";

    emit cdMessageArrived(*messageTopic, *message);

    // 释放对象
    delete messageTopic;
    messageTopic = nullptr;

    delete message;
    message = nullptr;
}
