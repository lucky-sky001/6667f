#include "mqttcommand.h"

MqttCommand:: MqttCommand(QObject *parent)
{
    // 初始化全局对象为 nullptr
    m_client = nullptr;
    connOpts = nullptr;
    cb = nullptr;

    //平台对接构造函数
    mqttPlatConnect();      //连接mqtt平台，可参考
    printf("[ %s %d ]----- ------------------------------------ \n",__func__,__LINE__);
}

/**
 * 释放掉子线程
 */
MqttCommand::~MqttCommand()
{

    if (nullptr != m_client) {
        delete m_client;
        m_client = nullptr;
    }
    if (nullptr != connOpts) {
        delete connOpts;
        connOpts = nullptr;
    }
    if (nullptr != cb) {
        delete cb;
        cb = nullptr;
    }
    /*
    if (nullptr != subscribeListener) {
        delete subscribeListener;
        subscribeListener = nullptr;
    }*/
}

void MqttCommand::mqttPlatConnect()
{
    return ;
    QString addressVal = "tcp://111.112.113.114:1884";  // mqtt 连接的服务器地址

    // 获取主机地址和端口
    int hostIndex = addressVal.indexOf(":", 0);
    int portIndex = addressVal.indexOf(":", 6);
    QString mqttHost  = addressVal.mid(hostIndex+3, portIndex-6);  // 主机地址
    QString mqttPort = addressVal.mid(portIndex+1);
    bool formalUrl = true;
    // 设置 MQTT 主机地址和端口
    mqttSetHostAndPort(mqttHost, mqttPort, formalUrl);
    printf("[ %s %d ]----- ------------------------------------ \n",__func__,__LINE__);

    // 获取 userName 的值
    QString userNameVal("username");  // 用户名
    QString passWordVal("password");  // 用户名

    // 设置 MQTT 用户名、密码
    mqttSetUsernameAndPassword(userNameVal, passWordVal);

    // 连接 MQTT 服务器
    mqttConnect();
    printf("[ %s %d ]----- ------------------------------------ \n",__func__,__LINE__);
}

/**
 * @brief 设置 MQTT 服务器的主机地址和端口号，还有 ClientID
 * @param mqttHost
 * @param mqttPort
 * @param fromalSite
 */
void MqttCommand::mqttSetHostAndPort(QString mqttHost, QString mqttPort, bool formalSite)
{
    // MQTT 服务器地址
    QString *mqttAddress;
    if (formalSite) {
        mqttAddress = new QString("ssl://");
    } else {
        mqttAddress = new QString("tcp://");
    }
    mqttAddress->append(mqttHost);
    mqttAddress->append(":");
    mqttAddress->append(mqttPort);

    // 设置 ClientId
    QString *clientID = new QString("123456789");

    // 设置主机地址和端口号
    if (nullptr != m_client) {
        delete m_client;
        m_client = nullptr;
    }
    m_client = new mqtt::async_client(mqttAddress->toStdString(), clientID->toStdString());

    // 释放对象
    if (nullptr != mqttAddress) {
        delete mqttAddress;
        mqttAddress = nullptr;
    }

    if (nullptr != clientID) {
        delete clientID;
        clientID = nullptr;
    }
}

/**
 * @brief 设置 MQTT 的用户名和密码
 * @param username 连接到服务器所需的用户名
 * @param password 连接到服务器所需的密码
 */
void MqttCommand::mqttSetUsernameAndPassword(QString username, QString password)
{
    if (nullptr != connOpts) {
        delete connOpts;
        connOpts = nullptr;
    }
    // 设置用户名和密码
    connOpts = new mqtt::connect_options(username.toStdString(), password.toStdString());
    connOpts->set_mqtt_version(MQTTVERSION_DEFAULT);  // 设置使用的 MQTT 协议版本 # start with 3.1.1, and if that fails, fall back to 3.1 #
}

/**
 * @brief 连接到 MQTT 服务器
 */
void MqttCommand::mqttConnect()
{
    if (nullptr != m_client && !m_client->is_connected()) {

        qDebug() << "start to connect to MQTT Server!";

        // 设置连接前的配置信息
        setConnectOptions();

        try {
            // 连接 MQTT 服务器，使用了 SSL/TLS
            if (nullptr != m_client) {
                mqtt::token_ptr conntok = m_client->connect(*connOpts, nullptr, *cb);
                qDebug() << "Connecting...";
                conntok->wait();
            }

        } catch (const mqtt::exception& exc) {
            qDebug() << "Connection failed!";
        }
    } else {
        qDebug() << "The device has connected to the server!";
    }
}

/**
 * @brief 设置连接前的配置信息，包括 SSL 选项、遗嘱消息、"keep alive" 间隔、"clean session"
 */
void MqttCommand::setConnectOptions()
{
    // 生成下线状态的 json 数据
    StringBuffer onlineStateJsonBuffer;
    int param1 = 0;
    QByteArray param2;
    int64_t param3 = 0;
    getSendJson(onlineStateJsonBuffer, param1, param2, param3);

    // 配置 SSL 选项
    mqtt::ssl_options sslopts;
    sslopts.set_ssl_version(3);
    sslopts.set_verify(false);
    sslopts.set_enable_server_cert_auth(false);

    
    // 配置遗嘱消息
    QString willTopic = getCmdTopic("param1", "param2");  // 上下线主题
    QByteArray willPayload = onlineStateJsonBuffer.GetString();
    const int willQoS = 2;  // Qos
    bool willRetain = true;  // 消息是否保留在服务器
    mqtt::message *willMsg = new mqtt::message(willTopic.toStdString(), willPayload.toStdString(), willQoS, willRetain);
    mqtt::will_options *will = new mqtt::will_options(*willMsg);

    // 设置 SSL 选项、遗嘱消息、"keep alive" 间隔、"clean session"
    connOpts->set_will(*will);
    connOpts->set_keep_alive_interval(30);
    connOpts->set_clean_session(true);
    connOpts->set_ssl(sslopts);

    if (nullptr != cb) {
        delete cb;
        cb = nullptr;
    }
    // 初始化回调函数
    if (nullptr != m_client) {
        cb = new callback(*m_client, *connOpts);
    } else {
        // 释放对象
        if (nullptr != willMsg) {
            delete willMsg;
            willMsg = nullptr;
        }

        if (nullptr != will) {
            delete will;
            will = nullptr;
        }
        return;
    }
    // 连接成功后，订阅主题
    QObject::connect(cb, SIGNAL(cbConnected()),
                     this, SLOT(subscribeCmdTopic()));
    // 接收到 Message 后，处理 Message
    QObject::connect(cb, SIGNAL(cdMessageArrived(QString, QString)),
                     this, SLOT(mqttProcessMessageFromPlatform(QString, QString)),Qt::QueuedConnection);
    if (nullptr != m_client) {
        m_client->set_callback(*cb);
    }

    // 释放对象
    if (nullptr != willMsg) {
        delete willMsg;
        willMsg = nullptr;
    }

    if (nullptr != will) {
        delete will;
        will = nullptr;
    }
}

/**
* @brief 断开与 MQTT 服务器的连接
*/
void MqttCommand::mqttDisconnect()
{
    try {
        if (nullptr == m_client) {  // 如果 m_client 对象为空，仅释放 callback 对象
            // 释放 callback 对象
            if (nullptr != cb) {
                delete cb;
                cb = nullptr;
            }
            return;
        }

        if (m_client->is_connected()) {
            // 断开连接中
            qDebug() << "断开连接中...";
            mqtt::token_ptr conntok = m_client->disconnect();
            conntok->wait_for(2*1000);
            qDebug() << "Disconnected from MQTT server!";
        }

        // 释放 callback 对象
        if (nullptr != cb) {
            delete cb;
            cb = nullptr;
        }

        // 释放 m_client 对象
        if (nullptr != m_client) {
            delete m_client;
            m_client = nullptr;
        }
    } catch (const mqtt::exception& exc) {
        qDebug() << "断开连接失败！";

        // 释放 callback 对象
        if (nullptr != cb) {
            delete cb;
            cb = nullptr;
        }

        // 释放 m_client 对象
        if (nullptr != m_client) {
            delete m_client;
            m_client = nullptr;
        }
    }
}

/**
 * @brief 建立连接后，调用该函数: 
 *        1 订阅 "平台指令下发" 主题.
 *        2 上报设备上线消息.
 */
void MqttCommand::subscribeCmdTopic()
{
    QString param1,param2;
    try {
        // 订阅 "平台指令下发" 主题
        QString cmdTopic = getCmdTopic(param1, param2);  // "平台指令下发" 主题
        const int QoS = 2;  // 仅分发一次(不多不少)

        // 订阅命令下发主题
        if (nullptr != m_client) {
            // m_client->subscribe(cmdTopic.toStdString(), QoS, nullptr, *subscribeListener);
            m_client->subscribe(cmdTopic.toStdString(), QoS);
        } else {
            return;
        }

    } catch (const mqtt::exception& exc) {
        qDebug() << "subscribeCmdTopic() failed!";
    }
}

/**
 * @brief 发送相应的 JSON 内容到 MQTT 服务器
 * @param QString topic
 * @param QByteArray arr
 */
void MqttCommand::mqttPublish(QString topic, QByteArray arr)
{
  
    int QoS = 2;  // 发送 message 的 QoS

    // 发布 Message 到 MQTT 服务器
    try {
        auto msg = mqtt::make_message(topic.toStdString(), arr.toStdString(), QoS, true);
        // action_listener publishListener("Send Message");  // 动作监听器，监听主题上报的结果
        if (nullptr != m_client) {
            // m_client->publish(msg, nullptr, publishListener)->wait_for(5*1000);
            m_client->publish(msg)->wait_for(2*1000);
        }
    } catch (const mqtt::exception& exc) {
        qDebug() << "Could not publish message";
    }
}

/**
 * @brief 平台下发指令
 */
void MqttCommand::mqttProcessMessageFromPlatform(QString messageTopic, QString message)
{
    qDebug() << "\nmqttProcessMessageFromPlatform()";

    // 组合 平台指令下发 的主题：cmdTopic
    QString cmdTopic = getCmdTopic("param1", "param2");

    if (messageTopic == cmdTopic) {  // 检查收到的主题和平台指令下发主题是否一致
    
        //json解析
        
    }
}

/**
 * @brief 平台指令下发主题
 * @param param1
 * @param param1
 * @return cmdTopic
 */
QString MqttCommand::getCmdTopic(QString param1, QString param2)
{
    //组合主题，方便进行主题对比
    QString cmdTopic;
    cmdTopic.append("param1/");
    cmdTopic.append(param1);
    cmdTopic.append("param2/");
    cmdTopic.append(param1);
    return cmdTopic;
}

/**
 * @brief  生成需要发送的 json 对象
 * @param param1
 * @param param2
 * @param param3
 */
void MqttCommand::getSendJson(StringBuffer &replySetDeviceConfigJsonBuffer, int param1, QByteArray param2, int64_t param3)
{
    StringBuffer dataJsonBuffer;
    Writer<StringBuffer> dataWriter(dataJsonBuffer);
    Writer<StringBuffer> writer(replySetDeviceConfigJsonBuffer);

    // 生成 dataJsonBuffer
    dataWriter.StartObject();
    {
    dataWriter.Key("param1");
    dataWriter.Int(param1);
    dataWriter.Key("data1");
    dataWriter.StartObject();
    {
    dataWriter.Key("param2");
    dataWriter.String(param2);
    dataWriter.Key("param");
    dataWriter.Null();
    dataWriter.Key("parambool");
    dataWriter.Bool(true);
    }
    dataWriter.EndObject();
    }
    dataWriter.EndObject();

    // 生成 replySetDeviceConfigJsonBuffer
    writer.StartObject();
    {
    writer.Key("data");
    writer.String(dataJsonBuffer.GetString());

    writer.Key("param3");
    writer.Int64(param3);

    }
    writer.EndObject();
}


void MqttCommand::GetThreadMsgSlot()
{
    qDebug() << this <<"thread_address="<< QThread::currentThread() <<"thread_id="<< QThread::currentThreadId();
}