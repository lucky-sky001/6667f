#include "mqttapi.h"

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

#include "mainwidget.h"

FACE_INFO_S *face_info_array;   //人脸数组
QString OnDutyFaceidCard;   //在岗人员
int face_count;
extern QMap<QString, QDateTime> lastCheckInTimeMap;
MqttApi *api;

MqttApi:: MqttApi(QObject *parent)
{
    // 初始化全局对象为 nullpt
    dm_handle = nullptr;
    mqtt_handle = nullptr;
    api = this;
    iccidthread = new Iccidthread();
    QObject::connect(iccidthread, &Iccidthread::autoiccidsingals, this, &MqttApi::changeiccidupload);
    iccidthread->start();

    mqttConnect(); 
    QObject::connect(api, &MqttApi::dataReceived, api, &MqttApi::dealmqttjson);

    after_work_timer = new QTimer(this);
    QObject::connect(after_work_timer, &QTimer::timeout, this, &MqttApi::AfterWorkSlot);

    afterWorkWorker = new AfterWorkWorker();
    QObject::connect(afterWorkWorker, &AfterWorkWorker::afterworksingals, this, &MqttApi::AfterWorkQStringSlot);
    QObject::connect(afterWorkWorker, &AfterWorkWorker::remainingTimeChanged, this, &MqttApi::getmsgLable);
    autotime = new Autotime();
    QObject::connect(autotime, &Autotime::autoafterworksingals, this, &MqttApi::AfterWorkQStringSlot);


    printf("[ %s %d ]----- ------------------------------------ \n",__func__,__LINE__);
    //subscribeCmdTopic();
    initfacesql();
    int faceRecogSwitch = 0;
    double authExpire = 10;
    int faceAlgValue = 20;
    int isBioassay = 0;

    QString jsontxt = "{\"attendanceSettingSwitch\":" + QString::number(faceRecogSwitch) +
                    ",\"authExpire\":" + QString::number(authExpire) +
                    ",\"faceAlgValue\":" + QString::number(faceAlgValue) +
                    ",\"isBioassay\":" + QString::number(isBioassay) + "}";

    QFile file("/userdata/faceconfig.json");

    // 检查文件是否存在
    if (file.exists()) {
        qDebug() << "File already exists. Skipping creation.";
    } else {
        if (!file.open(QIODevice::WriteOnly)) {
            qWarning("Cannot open file for writing.");
            return;
        }

        QTextStream out(&file);
        out << jsontxt;

        file.close();
        qDebug() << "File created and written successfully.";
    }
    QThread::currentThread()->msleep(2000);  // 休眠1秒
    iccid_m = iccidthread->geticcidcard();
    
    staticdataupload();
    afterWorkWorker->start(); 
    autotime->start();
    
}
//函数保存faceconfig 参入int double int int 868                            
/**
 * 释放掉子线程
 */
MqttApi::~MqttApi()
{

    if (nullptr != dm_handle) {
        delete dm_handle;
        dm_handle = nullptr;
    }
    if (nullptr != mqtt_handle) {
        delete mqtt_handle;
        mqtt_handle = nullptr;
    }
    database_exit();
}

/* 位于platform/giot_port文件夹下的系统适配函数集合 */
extern giot_sysdep_portfile_t giot_sysdep_portfile;

static pthread_t g_mqtt_process_thread;
static pthread_t g_mqtt_recv_thread;
static uint8_t g_mqtt_process_thread_running = 0;
static uint8_t g_mqtt_recv_thread_running = 0;

int32_t demo_send_property_post(void *dm_handle, char *params);


/* 日志回调函数, SDK的日志会从这里输出 */
int32_t demo_state_logcb(int32_t code, char *message)
{
    printf("code: %d, message: %s", code, message);
    return 0;
}

/* MQTT事件回调函数, 当网络连接/重连/断开时被触发, 事件定义见core/giot_mqtt_api.h */
void demo_mqtt_event_handler(void *handle, const giot_mqtt_event_t *event, void *userdata)
{
    switch (event->type)
    {
        /* SDK因为用户调用了giot_mqtt_connect()接口, 与mqtt服务器建立连接已成功 */
        case GIOT_MQTTEVT_CONNECT:
        {
            printf("GIOT_MQTTEVT_CONNECT\n");
        }
        break;

        /* SDK因为网络状况被动断连后, 自动发起重连已成功 */
        case GIOT_MQTTEVT_RECONNECT:
        {
            printf("GIOT_MQTTEVT_RECONNECT\n");
        }
        break;

        /* SDK因为网络的状况而被动断开了连接, network是底层读写失败, heartbeat是没有按预期得到服务端心跳应答 */
        case GIOT_MQTTEVT_DISCONNECT:
        {
            char *cause = (event->data.disconnect == GIOT_MQTTDISCONNEVT_NETWORK_DISCONNECT) ? ("network disconnect") : ("heartbeat disconnect");
            printf("GIOT_MQTTEVT_DISCONNECT: %s\n", cause);
        }
        break;

        default:
        {
            printf("default\n");
        }
    }
}

// QString parseIdCard(const QJsonObject& jsonObject) {
//     if (!jsonObject.contains("payload")||!jsonObject["payload"].isObject()) {
//         qDebug()<<"!contains payload"<<jsonObject;
//         return "";
//     }
//     QJsonObject payload = jsonObject["payload"].toObject();
//     if(!payload.contains("idCard")){
//         qDebug()<<"!contains idCard"<<payload;
//         return ""; 
//     }
//     QVariant idCardVariant = payload["idCard"].toVariant();
//     QString idCard = idCardVariant.toString();
//     if(idCard.size()!=18){
//         qDebug()<<"size != 18 "<<idCard;
//         return ""; 
//     }   
//     return idCard;
// }
QStringList parseIdCard(const QJsonObject& jsonObj) {
    QStringList idCards;
    if (jsonObj.contains("payload")) {
        QJsonValue payloadValue = jsonObj["payload"];

        if (payloadValue.isObject()) {
            QJsonObject payloadObj = payloadValue.toObject();
            if (payloadObj.contains("idCard")) {
                QString idCard = payloadObj["idCard"].toString();
                if (idCard.length() == 18) {
                    if (idCards.contains(idCard)) {
                        return QStringList() << "Duplicate";  // 如果存在重复，返回空列表
                    }
                    idCards.append(idCard);
                } else {
                    return QStringList();
                }
            } else {
                return QStringList();  
            }
        } else if (payloadValue.isArray()) {
            QJsonArray payloadArray = payloadValue.toArray();
            for (const QJsonValue& value : payloadArray) {
                if (value.isObject()) {
                    QJsonObject item = value.toObject();
                    if (item.contains("idCard")) {
                        QString idCard = item["idCard"].toString();
                        if (idCard.length() == 18) {
                            if (idCards.contains(idCard)) {
                                return QStringList() << "Duplicate";  // 如果存在重复，返回空列表
                            }
                            idCards.append(idCard);
                        } else {
                            return QStringList();
                        }
                    }
                }
            }
        }
    }

    return idCards;
}

/* giot_mqtt_process, 包含心跳发送和QoS1消息重发 */
void *demo_mqtt_process_thread(void *args)
{
    int32_t res = STATE_SUCCESS;

    while (g_mqtt_process_thread_running)
    {
        res = giot_mqtt_process(args);
        if (res == STATE_USER_INPUT_EXEC_DISABLED)
        {
            break;
        }
        sleep(1);
    }
    return NULL;
}

/* giot_mqtt_recv, 包含网络自动重连和从服务器收取MQTT消息 */
void *demo_mqtt_recv_thread(void *args)
{
    int32_t res = STATE_SUCCESS;

    while (g_mqtt_recv_thread_running)
    {
        res = giot_mqtt_recv(args);
        if (res < STATE_SUCCESS)
        {
            if (res == STATE_USER_INPUT_EXEC_DISABLED)
            {
                break;
            }
            sleep(1);
        }
    }
    return NULL;
}

/* 用户数据接收处理回调函数 */
void demo_dm_recv_handler(void *dm_handle, const giot_dm_recv_t *recv, void *userdata)
{
    printf("demo_dm_recv_handler, type = %d\r\n", recv->type);

    switch (recv->type)
    {
    /* info 上报应答, 获取期望属性值或者删除期望属性值的应答 */
    case GIOT_DMRECV_INFO_REPLY:
    {
        printf("info_reply msg_id = %.*s, code = %d, data = %.*s, message = %.*s\r\n",
               recv->data.generic_reply.msg_id_len,
               recv->data.generic_reply.msg_id,
               recv->data.generic_reply.code,
               recv->data.generic_reply.data_len,
               recv->data.generic_reply.data,
               recv->data.generic_reply.message_len,
               recv->data.generic_reply.message);

        break;
    }

    /* 收到OTA升级指令 */
    case GIOT_DMRECV_OTA_UPGRADE:
    {
        printf("ota cmd  %s %s %s %s %s %s %s %d \r\n",
               recv->data.ota_upgrade_invoke.version,
               recv->data.ota_upgrade_invoke.url,
               recv->data.ota_upgrade_invoke.policy,
               recv->data.ota_upgrade_invoke.mode,
               recv->data.ota_upgrade_invoke.fm_type,
               recv->data.ota_upgrade_invoke.sign_method,
               recv->data.ota_upgrade_invoke.sign_value,
               recv->data.ota_upgrade_invoke.size);

        break;
    }

    /* 事件上报, 获取期望属性值或者删除期望属性值的应答 */
    case GIOT_DMRECV_GENERIC_REPLY:
    {
        printf("event_reply msg_id = %.*s, code = %d, data = %.*s, message = %.*s\r\n",
               recv->data.generic_reply.msg_id_len,
               recv->data.generic_reply.msg_id,
               recv->data.generic_reply.code,
               recv->data.generic_reply.data_len,
               recv->data.generic_reply.data,
               recv->data.generic_reply.message_len,
               recv->data.generic_reply.message);
    }
    break;

    /* 属性设置 */
    case GIOT_DMRECV_PROPERTY_SET:
    {
        char params[256];
        printf("msg_id = %.*s, params = %.*s\r\n",
               recv->data.generic_reply.msg_id_len,
               recv->data.property_set.msg_id,
               recv->data.property_set.params_len,
               recv->data.property_set.params);
        snprintf(params, sizeof(params), "%.*s",
                 recv->data.property_set.params_len,
                 recv->data.property_set.params);
        demo_send_property_post(dm_handle, params);
        /* TODO: 以下代码演示如何对来自云平台的属性设置指令进行应答, 用户可取消注释查看演示效果 */
        /*
        {
            giot_dm_msg_t msg;

            memset(&msg, 0, sizeof(giot_dm_msg_t));
            msg.type = GIOT_DMMSG_PROPERTY_SET_REPLY;
            msg.data.property_set_reply.msg_id = recv->data.property_set.msg_id;
            msg.data.property_set_reply.code = 200;
            msg.data.property_set_reply.data = "{}";
            int32_t res = giot_dm_send(dm_handle, &msg);
            if (res < 0) {
                printf("giot_dm_send failed\r\n");
            }
        }
        */
    }
    break;

    /* 异步服务调用 */
    case GIOT_DMRECV_ASYNC_SERVICE_INVOKE:
    {
        printf("msg_id = %.*s, service_id = %.*s, params = %.*s\r\n",
               recv->data.generic_reply.msg_id_len,
               recv->data.async_service_invoke.msg_id,
               recv->data.async_service_invoke.service_id_len,
               recv->data.async_service_invoke.service_id,
               recv->data.async_service_invoke.params_len,
               recv->data.async_service_invoke.params);

        /* TODO: 以下代码演示如何对来自云平台的异步服务调用进行应答, 用户可取消注释查看演示效果
         *
         * 注意: 如果用户在回调函数外进行应答, 需要自行保存msg_id, 因为回调函数入参在退出回调函数后将被SDK销毁, 不可以再访问到
         */
        {
            char msgid[128];
            memset(msgid, 0x00,128);
            memcpy(msgid,recv->data.async_service_invoke.msg_id,recv->data.generic_reply.msg_id_len);
            char data[4096];
            memset(data, 0x00,4096);
            memcpy(data,recv->data.async_service_invoke.params, recv->data.async_service_invoke.params_len);
            QByteArray jsonString(data);
            QString responseString;
            emit api->dataReceived(jsonString,responseString,msgid,recv->data.async_service_invoke.msg_id_len);

        }
    }
    break;

    default:
        break;
    }
}

/* 属性上报函数演示 */
int32_t demo_send_property_post(void *dm_handle, char *params)
{
    giot_dm_msg_t msg;

    memset(&msg, 0, sizeof(giot_dm_msg_t));
    msg.type = GIOT_DMMSG_PROPERTY_POST;
    msg.time_ms = 0;
    msg.data.property_post.params = params;

    return giot_dm_send(dm_handle, &msg);
}

/* 事件上报函数演示 */
int32_t demo_send_event_post(void *dm_handle, char *event_id, char *params)
{
    giot_dm_msg_t msg;

    memset(&msg, 0, sizeof(giot_dm_msg_t));
    msg.type = GIOT_DMMSG_EVENT_POST;
    msg.time_ms = 0;
    msg.data.event_post.event_id = event_id;
    msg.data.event_post.params = params;

    return giot_dm_send(dm_handle, &msg);
}



/* 上报OTA 进度 */
int32_t demo_send_ota_progress(void *dm_handle, char *params)
{
    giot_dm_msg_t msg;

    memset(&msg, 0, sizeof(giot_dm_msg_t));
    msg.type = GIOT_DMMSG_OTA_PROGRESS;
    msg.data.meta_info.method = "zl.meta.post";
    msg.data.ota_progress.params = params;
    qDebug()<<"-----------------msg----------------"<<endl;
    return giot_dm_send(dm_handle, &msg);
}

/* info上报函数演示 */
int32_t demo_send_meta_info(void *dm_handle, char *params)
{
    giot_dm_msg_t msg;

    memset(&msg, 0, sizeof(giot_dm_msg_t));
    msg.type = GIOT_DMMSG_META_INFO;
    msg.data.meta_info.method = "zl.meta.post";
    msg.data.meta_info.params = params;

    return giot_dm_send(dm_handle, &msg);
} 


/**
 * @brief 连接到 MQTT 服务器
 */
void MqttApi::mqttConnect()
{
    int32_t res = STATE_SUCCESS;
    /* 筑联平台的域名后缀 */
    char *url = "iot-test.glodon.com";

    /* MQTT 目的端口 */
    uint16_t port = 1883;
    
    /* 业务数据加密开关 */
    uint8_t encrypt = NEED_ENCRYPT;

    /* mqtt 保活时长 */
    uint16_t keep_alive_sec = 60;

    /* 设备的三元组 客户 */
    // char *model_id = "0635751d3fd94041a2ad01b7d312fb79";
    // char *device_id = "aab73dfb3f7b464b8fcc1492a1dddda7";
    // char *device_token = "cf8dc3fab2e648d9ac4a506287a18f5c";

    QString deviceSN = getDeviceSN();
    // 2. 生成签名
    const QString modelToken = "e672b7c0238e43529f3cab2657988567";
    QString sign = generateSignature(deviceSN, modelToken);
    // 3. 构建请求
    QNetworkRequest request;
    request.setUrl(QUrl("https://iot-test.glodon.com:9000/public-giot/device/device-triplet"));
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    QJsonObject jsonBody;
    jsonBody["modelId"] = "0635751d3fd94041a2ad01b7d312fb79";
    jsonBody["sn"] = deviceSN;
    jsonBody["sign"] = sign;
    // 4. 发送请求
    QNetworkAccessManager *manager = new QNetworkAccessManager(this);
    QNetworkReply *reply = manager->post(request, QJsonDocument(jsonBody).toJson());
    // 5. 异步转同步处理
    QEventLoop eventLoop;
    QTimer::singleShot(5000, &eventLoop, &QEventLoop::quit); // 5秒超时
    connect(reply, &QNetworkReply::finished, &eventLoop, &QEventLoop::quit);
    eventLoop.exec();

    // 6. 处理响应
    if (reply->error() == QNetworkReply::NoError) {
        QByteArray response = reply->readAll();
        //解析结果 model_id1 device_id1 device_token1

        qDebug().noquote() << "Response:" << response;
    } else {
        qDebug() << "Error:" << reply->errorString();
    }

    // 7. 清理资源
    reply->deleteLater();
    manager->deleteLater();




    char *model_id = "0635751d3fd94041a2ad01b7d312fb79";
    char *device_id = "2a70c8f8f77c4f77a0185c7708473a0f";
    char *device_token = "540bc76ddab24165809fa1fc3f372ec9";


    /* 配置SDK的底层依赖 */
    giot_sysdep_set_portfile(&giot_sysdep_portfile);

    /* 配置SDK的日志输出 */
    giot_state_set_logcb(demo_state_logcb);

    /* 创建1个MQTT客户端实例并内部初始化默认参数 */
    mqtt_handle = giot_mqtt_init();
    if (mqtt_handle == NULL)
    {
        printf("giot_mqtt_init failed\n");
        return -1;
    }

    /* 配置MQTT服务器地址 */
    giot_mqtt_setopt(mqtt_handle, GIOT_MQTTOPT_HOST, (void *)url);
    /* 配置MQTT服务器端口 */
    giot_mqtt_setopt(mqtt_handle, GIOT_MQTTOPT_PORT, (void *)&port);
    /* 配置设备productKey */
    giot_mqtt_setopt(mqtt_handle, GIOT_MQTTOPT_PRODUCT_KEY, (void *)model_id);
    /* 配置设备deviceName */
    giot_mqtt_setopt(mqtt_handle, GIOT_MQTTOPT_DEVICE_NAME, (void *)device_id);
    /* 配置设备deviceSecret */
    giot_mqtt_setopt(mqtt_handle, GIOT_MQTTOPT_DEVICE_SECRET, (void *)device_token);
    /* 设置数据加密开关 */
    giot_mqtt_setopt(mqtt_handle, GIOT_MQTTOPT_SECURITY_MODE, &encrypt);
    /* 配置MQTT事件回调函数 */
    giot_mqtt_setopt(mqtt_handle, GIOT_MQTTOPT_EVENT_HANDLER, (void *)demo_mqtt_event_handler);

    /* 配置MQTT事件回调函数 */
    giot_mqtt_setopt(mqtt_handle, GIOT_MQTTOPT_KEEPALIVE_SEC, (void *)&keep_alive_sec);

    /* 创建DATA-MODEL实例 */
    dm_handle = giot_dm_init();
    if (dm_handle == NULL)
    {
        printf("giot_dm_init failed");
        return -1;
    }
    /* 配置MQTT实例句柄 */
    giot_dm_setopt(dm_handle, GIOT_DMOPT_MQTT_HANDLE, mqtt_handle);
    /* 配置消息接收处理回调函数 */
    giot_dm_setopt(dm_handle, GIOT_DMOPT_RECV_HANDLER, (void *)demo_dm_recv_handler);

    /* 与服务器建立MQTT连接 */
    res = giot_mqtt_connect(mqtt_handle);
    if (res < STATE_SUCCESS)
    {
        /* 尝试建立连接失败, 销毁MQTT实例, 回收资源 */
        giot_dm_deinit(&dm_handle);
        giot_mqtt_deinit(&mqtt_handle);
        printf("giot_mqtt_connect failed: -0x%04X\n", -res);
        return -1;
    }

    /* 创建一个单独的线程, 专用于执行giot_mqtt_process, 它会自动发送心跳保活, 以及重发QoS1的未应答报文 */
    g_mqtt_process_thread_running = 1;
    res = pthread_create(&g_mqtt_process_thread, NULL, demo_mqtt_process_thread, mqtt_handle);
    if (res < 0)
    {
        printf("pthread_create demo_mqtt_process_thread failed: %d\n", res);
        giot_dm_deinit(&dm_handle);
        giot_mqtt_disconnect(mqtt_handle);
        giot_mqtt_deinit(&mqtt_handle);
        return -1;
    }

    /* 创建一个单独的线程用于执行giot_mqtt_recv, 它会循环收取服务器下发的MQTT消息, 并在断线时自动重连 */
    g_mqtt_recv_thread_running = 1;
    res = pthread_create(&g_mqtt_recv_thread, NULL, demo_mqtt_recv_thread, mqtt_handle);
    if (res < 0)
    {
        printf("pthread_create demo_mqtt_recv_thread failed: %d\n", res);
        giot_dm_deinit(&dm_handle);
        giot_mqtt_disconnect(mqtt_handle);
        giot_mqtt_deinit(&mqtt_handle);
        return -1;
    }
}



/**
* @brief 断开与 MQTT 服务器的连接
*/
void MqttApi::mqttDisconnect()
{
    int32_t res = STATE_SUCCESS;
    /* 停止收发动作 */
    g_mqtt_process_thread_running = 0;
    g_mqtt_recv_thread_running = 0;

    /* 断开MQTT连接, 一般不会运行到这里 */
    res = giot_mqtt_disconnect(mqtt_handle);
    if (res < STATE_SUCCESS)
    {
        giot_dm_deinit(&dm_handle);
        giot_mqtt_deinit(&mqtt_handle);
        printf("giot_mqtt_disconnect failed: -0x%04X\n", -res);
        return -1;
    }

    pthread_join(g_mqtt_process_thread, NULL);
    pthread_join(g_mqtt_recv_thread, NULL);

    /* 销毁DATA-MODEL实例, 一般不会运行到这里 */
    res = giot_dm_deinit(&dm_handle);
    if (res < STATE_SUCCESS) {
        printf("giot_dm_deinit failed: -0x%04X\n", -res);
        return -1;
    }

    /* 销毁MQTT实例, 一般不会运行到这里 */
    res = giot_mqtt_deinit(&mqtt_handle);
    if (res < STATE_SUCCESS)
    {
        printf("giot_mqtt_deinit failed: -0x%04X\n", -res);
        return -1;
    }

}

// 函数定义：返回当前时间，格式为 yyyy-MM-dd HH:mm:ss  
QString MqttApi::getCurrentTime()  
{  
    // 获取当前时间  
    QDateTime currentDateTime = QDateTime::currentDateTime();  
  
    // 格式化时间字符串  
    QString format = "yyyy-MM-dd HH:mm:ss";  
    QString formattedDateTime = currentDateTime.toString(format);  
  
    return formattedDateTime;  
}

// QString MqttApi::generateSignature(const QString &sn, const QString &token) {
//         // // AES-128-CBC加密，使用token派生密钥和IV
//         // QAesEncryption aes(QAesEncryption::AES_128, QAesEncryption::CBC);
        
//         // // 派生密钥（取token前16字节的SHA256哈希）
//         // QByteArray key = QCryptographicHash::hash(
//         //     token.left(16).toUtf8(), 
//         //     QCryptographicHash::Sha256
//         // ).left(16);

//         // // 派生IV（取token后16字节的MD5哈希）
//         // QByteArray iv = QCryptographicHash::hash(
//         //     token.right(16).toUtf8(), 
//         //     QCryptographicHash::Md5
//         // ).left(16);

//         // // 加密原始数据（SN + token）
//         // QByteArray rawData = QString("%1:%2").arg(sn, token).toUtf8();
//         // QByteArray encrypted = aes.encode(rawData, key, iv);

//         // return encrypted.toBase64();
// }




QString MqttApi::generateSignature(const QString &sn, const QString &token) {
    // 派生密钥（取token前16字节的SHA256哈希）
    QByteArray tokenLeft16 = token.left(16).toUtf8();
    unsigned char sha256Hash[SHA256_DIGEST_LENGTH];
    SHA256_CTX sha256;
    SHA256_Init(&sha256);
    SHA256_Update(&sha256, tokenLeft16.data(), tokenLeft16.length());
    SHA256_Final(sha256Hash, &sha256);
    QByteArray key(reinterpret_cast<char*>(sha256Hash), 16);

    // 派生IV（取token后16字节的MD5哈希）
    QByteArray tokenRight16 = token.right(16).toUtf8();
    unsigned char md5Hash[MD5_DIGEST_LENGTH];
    MD5_CTX md5;
    MD5_Init(&md5);
    MD5_Update(&md5, tokenRight16.data(), tokenRight16.length());
    MD5_Final(md5Hash, &md5);
    QByteArray iv(reinterpret_cast<char*>(md5Hash), 16);

    // 准备原始数据（SN + token）
    QByteArray rawData = QString("%1:%2").arg(sn, token).toUtf8();
    
    // PKCS7填充
    int blockSize = 16;
    int padding = blockSize - (rawData.size() % blockSize);
    if (padding == 0) padding = blockSize;
    for (int i = 0; i < padding; ++i) {
        rawData.append(static_cast<char>(padding));
    }

    // AES-128-CBC加密
    EVP_CIPHER_CTX *ctx = EVP_CIPHER_CTX_new();
    EVP_EncryptInit_ex(ctx, EVP_aes_128_cbc(), NULL, 
                      reinterpret_cast<const unsigned char*>(key.constData()),
                      reinterpret_cast<const unsigned char*>(iv.constData()));
    
    QByteArray encryptedData;
    encryptedData.resize(rawData.size() + AES_BLOCK_SIZE);
    
    int len;
    EVP_EncryptUpdate(ctx, reinterpret_cast<unsigned char*>(encryptedData.data()), &len,
                     reinterpret_cast<const unsigned char*>(rawData.constData()), rawData.size());
    
    int finalLen;
    EVP_EncryptFinal_ex(ctx, reinterpret_cast<unsigned char*>(encryptedData.data()) + len, &finalLen);
    
    encryptedData.resize(len + finalLen);
    EVP_CIPHER_CTX_free(ctx);
    
    return encryptedData.toBase64();
}


QString MqttApi::getDeviceSN(){
    return "1122334455667788";
}

// 函数定义：返回当前时间，格式为 整型
qint64 MqttApi::getCurrentTimeint()  
{  
    // 获取当前日期和时间
    QDateTime currentTime = QDateTime::currentDateTime();
 
    // 转换为毫秒级的整型时间戳
    qint64 timestamp = currentTime.toMSecsSinceEpoch();
  
    return timestamp;  
}

/**
 * @brief 建立连接后，调用该函数: 
 *        1 订阅 "平台指令下发" 主题.
 *        2 上报设备上线消息.                                        
 */
void MqttApi::subscribeCmdTopic()
{
    char post_data[10240]={0};
    QString iccid = Setthingspart::getInstance().getICCID();
    if(iccid.size() > 10)   //测试用
        iccid_m = iccid;
    QString imei = Setthingspart::getInstance().getIMEI();
    sprintf(post_data, "{\"metadata\":{\"iccid\":\"%s\",\"imei\":\"%s\",\"specModel\":\"%s\",\"versionType\": %d,\"versionCode\": \"%s\",\"uploadTime\": \"%lld\"}}", iccid.toUtf8().data(),imei.toUtf8().data(),specModel,versionType,versionCode,getCurrentTimeint());
    demo_send_meta_info(dm_handle, post_data);
   
    // char post_data1[10240]= "{\"swVersionInfo\":\"{\"packageKind\":\"padApp\",\"versionNo\":\"1.0.0\"}\"}";
    // demo_send_meta_info(dm_handle, post_data1);
}


void MqttApi::GetThreadMsgSlot()
{
    qDebug() << this <<"thread_address="<< QThread::currentThread() <<"thread_id="<< QThread::currentThreadId();
}

int MqttApi::downloadImg(QString imageHttp, QString imagePath) {
    // 使用 wget 命令下载图片
    QString command;
    QString encodedUrl = QUrl::toPercentEncoding(imageHttp);
    command="wget -O "+imagePath+" \""+imageHttp+"\"";
    command.remove("\\");
    qDebug()<<"command : "<<command<<endl;
    QProcess process;
    process.start(command);
    process.waitForFinished(-1); // 阻塞直到命令执行完成

    // 检查执行结果
    if (process.exitCode() != 0) {
        qDebug() << "wget failed with error:" << process.errorString();
        qDebug() << "Standard error output:" << process.readAllStandardError();
        return -1;
    }

    int width, height, channels;
    unsigned char *data = stbi_load(imagePath.toUtf8().data(), &width, &height, &channels, 0);
    if (!data) {
        qDebug() << "stbi_load failed : " << stbi_failure_reason();
        return -2;
    }

    qDebug() << "size : " << width << "x" <<height << "channels:" <<channels;
    stbi_write_jpg(imagePath.toUtf8().data(), width, height, 3, data, 90);

    QThread::msleep(1000); // 延迟 100ms

    stbi_image_free(data); // 必须手动释放内存

    // 检查文件是否成功保存且有效
    QFile file(imagePath);
    if (!file.exists()) {
        qDebug() << "Downloaded file does not exist.";
        return -2;
    }

    system("sync");   

    QThread::msleep(1000); // 延迟 100ms
    qDebug()<<"------------path--------------"<<imagePath<<endl;
    // 验证图片是否可加载
    QImage image(imagePath);
    if (image.isNull()) {
        qDebug() << "Downloaded file is not a valid image.";
    }
    QImageReader reader(imagePath);
    if (!reader.canRead()) {
        qDebug() << "图片加载失败原因:" << reader.errorString(); 
        qDebug() << "支持的格式:" << QImageReader::supportedImageFormats();
        return -3;
    }
    qDebug() << "Image saved to:" << imagePath;
    return 0;
}


void MqttApi::checkAndDownloadImages(FACE_INFO_S *face_info_array, int size) {  
    QDir userDataDir("/userdata/Image/face/");  
    if (!userDataDir.exists()) {  
        userDataDir.mkpath(".");  
    }  
  
    for (int i = 0; i < size; ++i) {  
        FACE_INFO_S &faceInfo = face_info_array[i];  
  
        QString imagePath = QString::fromLocal8Bit(faceInfo.imagepath);  
        QFileInfo fileInfo(imagePath);  
  
        if (!fileInfo.exists()) {  
            QString imageHttp = QString::fromLocal8Bit(faceInfo.imagehttp);  
            //QString idCard = QString::fromLocal8Bit(faceInfo.idCard);  
            // QString savePath = userDataDir.absoluteFilePath(idCard + ".jpg");  
            int ret = downloadImg(imageHttp,imagePath);
            if(!ret)
            {
                emit AddNewFacePhotoForVisitor(imagePath);
            }
        }
        else {  
            qDebug() << "Image already exists:" << imagePath;  
        }  

    }  
}


void MqttApi::initfacesql()
{
    int ret = database_init();
    if(ret)
    {
        printf("database_init fail\n");
    }
    int count = 3000;  
    qDebug() << "database_init suc";  
    face_info_array = database_get_data(&count);  
    if (face_info_array== NULL) {  
        qDebug() << "database_get_data fail"; 
        free_face_info_array(face_info_array, count);  
    }
     qDebug() << "count:" << count;  
    checkAndDownloadImages(face_info_array,count);
    qDebug() << "checkAndDownloadImages";  
    face_count = count;
}

bool MqttApi::parseJson(const QString &jsonString, QJsonObject &payload, QString &type, QString &uuid) {  
    // 将 QString 转换为 QByteArray，因为 QJsonDocument 需要 QByteArray  
    QByteArray jsonBytes = jsonString.toUtf8();  
  
    // 解析 JSON 文档  
    QJsonParseError parseError;  
    QJsonDocument jsonDoc = QJsonDocument::fromJson(jsonBytes, &parseError);  
  
    // 检查解析错误  
    if (parseError.error != QJsonParseError::NoError) {  
        qWarning() << "JSON 解析错误:" << parseError.errorString();  
        return false;  
    }  
  
    // 检查是否是一个对象  
    if (!jsonDoc.isObject()) {  
        qWarning() << "JSON 不是对象";  
        return false;  
    }  
  
    // 获取 JSON 对象  
    QJsonObject jsonObj = jsonDoc.object();  
  
    // 提取 type 和 uuid  
    type = jsonObj.value("type").toString();  
    uuid = jsonObj.value("uuid").toString();  
  
    // 提取 payload，并将其转换为 QVariantMap  
    payload = jsonObj.value("payload").toObject();  

    return true;  
}

/**
 * @brief 解析和处理函数
 * @param param
 * @param data
 * @return 
 */
void MqttApi::dealmqttjson( QString jsonString, QString responseString,char *msg_id,int msg_id_len) {  
    QJsonObject payload;  
    QString type;  
    QString uuid;  
    qDebug() << "dealmqttjson:"<<jsonString;  
    if (!parseJson(jsonString, payload, type, uuid)) {  
        qDebug() << "JSON fail";  
        return;  
    }
    qDebug()<<"------------------------msg_id : "<<msg_id<<endl;  
    qDebug()<<"payload"<<payload<<endl;
    QJsonDocument doc = QJsonDocument::fromJson(jsonString.toUtf8());

    // 检查解析是否成功
    if (doc.isObject()) 
        payload = doc.object();  // 获取根对象

    qDebug()<<"payload"<<payload<<endl;
    // 根据 type 调用不同的处理函数  
    if (type == "14020300") {  
        handleType14020300(payload,type);  
    } 
    else if (type == "14000400") {  
        handleType14020400(payload,type);  /*请求人脸库*/
    } 
    else if (type == "13000300") {  
        handleType13020300(payload,type);  /*下发人脸识别相关配置*/
    } 
    else if (type == "11000400") {  
        handleType11020400(payload,type);  //增加人脸信息
    }
    else if (type == "14000300") {  
        handleType14000300(payload,type);  //请求人脸配置
    }  
    else if (type == "11000410") {  
        handleType11000410(payload,type);  //批量增加人脸信息
    } 
    else if (type == "12000400") {  
        handleType12020400(payload,type);  //删除人脸信息
    } 
    else if (type == "13000400") {  
        handleType13020400(payload,type);  //更新人脸信息
    } 
    
    else {  
        // 处理未知类型或默认情况  
        qDebug() << "no down:" << type;  
    }  

    // 合成响应 JSON  
    QJsonObject responseObj;  
    responseObj["uuid"] = uuid;  
    responseObj["type"] = type;   
    responseObj["code"] = "C0200"; // 假设这是成功的状态码  
    responseObj["msg"] = "命令执行成功"; // 假设没有错误消息  
    responseObj["data"] = {}; // 空的 payload，或者根据处理结果填充 1217根据客户文档data字段暂时保留，返回为{}
    if(type.contains("24000400")||type.contains("14000300")){
        responseObj["data"] = payload;//返回人脸库
    }
    if (type.contains("jsonerror"))
    {
        responseObj["msg"] = "JSON无法解析"; // 假设没有错误消息 
        responseObj["code"] = "C0404"; // 假设这是成功的状态码 
        responseObj["type"] = type.remove("jsonerror");   
    }
    else if (type.contains("parmarmiss"))
    {
        responseObj["msg"] = "身份证号不合法"; // 假设没有错误消息 
        responseObj["code"] = "C0404"; // 假设这是成功的状态码 
        responseObj["type"] = type.remove("parmarmiss");   
    }
    else if (type.contains("reoeatedicard"))
    {
        responseObj["msg"] = "身份证重复"; // 假设没有错误消息 
        responseObj["code"] = "C0404"; // 假设这是成功的状态码 
        responseObj["type"] = type.remove("reoeatedicard");   
    }
    else if(type.contains("comparepass")){        
        responseObj["msg"] = "库中无此身份信息"; // 假设没有错误消息 
        responseObj["code"] = "C0404"; // 假设这是成功的状态码 
        responseObj["type"] = type.remove("comparepass"); 
    }
    else if (type.contains("vaulefail"))
    {
        responseObj["msg"] = "非法配置"; // 假设没有错误消息 
        responseObj["code"] = "C0404"; // 假设这是成功的状态码 
        responseObj["type"] = type.remove("vaulefail");   
    }
    else if (type.contains("Duplicate"))
    {
        responseObj["msg"] = "身份证重复"; // 假设没有错误消息 
        responseObj["code"] = "C0404"; // 假设这是成功的状态码 
        responseObj["type"] = type.remove("Duplicate");   
    }    
    else if (type.contains("downloadfail"))
    {
        responseObj["msg"] = "人脸图片加载失败/多人脸"; // 假设没有错误消息 
        responseObj["code"] = "C0404"; // 假设这是成功的状态码 
        responseObj["type"] = type.remove("downloadfail");   
    }    
    else if (type.contains("jpgfail"))
    {
        responseObj["msg"] = "人脸图片转义失败"; // 假设没有错误消息 
        responseObj["code"] = "C0404"; // 假设这是成功的状态码 
        responseObj["type"] = type.remove("jpgfail");   
    }    
    else if (type.contains("networkfail"))
    {
        responseObj["msg"] = "下载失败/无法连接下载地址"; // 假设没有错误消息 
        responseObj["code"] = "C0404"; // 假设这是成功的状态码 
        responseObj["type"] = type.remove("networkfail");   
    }
    else if (type.contains("noface"))
    {
        responseObj["msg"] = "无法识别人脸"; // 假设没有错误消息 
        responseObj["code"] = "C0404"; // 假设这是成功的状态码 
        responseObj["type"] = type.remove("noface");   
    }
    else if (type.contains("umlitepeople"))
    {
        responseObj["msg"] = "多人脸"; // 假设没有错误消息 
        responseObj["code"] = "C0404"; // 假设这是成功的状态码 
        responseObj["type"] = type.remove("umlitepeople");   
    }
    
    // 将 QJsonObject 转换为 QString  
    QJsonDocument responseDoc(responseObj);  
    responseString = responseDoc.toJson(QJsonDocument::Compact);  

    // 输出或处理响应字符串  
    qDebug() << "JSON:" << responseString; 

    giot_dm_msg_t msg;

    memset(&msg, 0, sizeof(giot_dm_msg_t));
    msg.type = GIOT_DMMSG_ASYNC_SERVICE_REPLY;
    msg.data.async_service_reply.msg_id = msg_id;
    msg.data.async_service_reply.msg_id_len = msg_id_len;
    msg.data.async_service_reply.code = 0;
    msg.data.async_service_reply.data =responseString.toUtf8().data();
    int32_t res = giot_dm_send(dm_handle, &msg);
    if (res < 0)
    {
        printf("giot_dm_send failed\r\n");
    }

    if (type == "13000300"||type == "11000400"||type == "11000410"||type == "12000400"||type == "13000400") {
        if(responseObj["code"] != "C0404"){  
            qDebug()<<"静态数据发生变动，触发上报"<<endl;
            staticdataupload(); 
        }
    }  
}  

void MqttApi::handleType14020300(QJsonObject &payload,  QString &type) {  

    SettingSqlite *sql = Setting::Sql_Get();
    int FaceThreshold = sql->getDBDataForFaceThreshold();
    int LiveSwitch = sql->getDBDataForLivingDetect();

    // payload["faceRecogSwitch"] = this->faceRecogSwitch;                  // 考勤开关 
    payload["specModel"] = "F6";                                 //Iccid
    payload["attendanceSettingSwitch"] = this->faceRecogSwitch;                  // 考勤开关  
    payload["authExpire"] = this->authExpire;                // 认证有效期0.5h  
    payload["faceAlgValue"] = FaceThreshold;                    // 人脸阈值      
    payload["isBioassay"] = LiveSwitch;                       // c 
    payload["Iccid"] = iccid_m;                                 //Iccid


    int count = 3000;
    FACE_INFO_S *face_info_array = database_get_data(&count);  
    if (face_info_array== NULL) {  

        free_face_info_array(face_info_array, count);  
    }
    QJsonArray faceDataArray;  
    for (int i=0;i<count;i++) {  
        QJsonObject faceDataObj = FaceInfoToJsonObject(face_info_array[i]);  
        faceDataArray.append(faceDataObj);  
    }  
    QJsonObject payloadObj;  
    payloadObj["driverList"] = faceDataArray;  

    // payload["beatInterval"] = 0.5;                   // 数据周期，心跳  
    // payload["faceIntegrity"] = 0.5;                  // 人脸完整度  
    // payload["isQualityDetec"] = 1;                   // 质量检测  
    // payload["rgbValue"] = 0.5;                       // 活体阈值  
    // payload["dimValue"] = 0.5;                       // 模糊度设置  
    // payload["illuminationValue"] = 0.5;              // 光照设置  
    // payload["shieldValue"] = 0.5;                    // 遮挡阈值  
    // payload["leftEyeShieldValue"] = 0.5;             // 左眼遮挡  
    // payload["rightEyeShieldValue"] = 0.5;            // 右眼遮挡  
    // payload["noseShieldValue"] = 0.5;                // 鼻子  
    // payload["mouthShieldValue"] = 0.5;               // 嘴巴  
    // payload["leftFaceShieldValue"] = 0.5;            // 左脸  
    // payload["rightFaceShieldValue"] = 0.5;           // 右脸  
    // payload["jawShieldValue"] = 0.5;                 // 下巴  
    // payload["attendanceSettingSwitch"] = 1;          // 考勤开关  
    // payload["LinkageBrakeSwitch"] = 0;               // 考勤制动开关  
    // payload["faceRecogCode"] = "xxxx";               // 人脸识别码  
    // payload["faceRecogCodeEnabled"] = "不可用";      // 人脸识别码启用状态 

    type = "24020300";
}
 
QJsonObject MqttApi::convertFaceInfoToJsonObject(const FACE_INFO_S &faceInfo) {  
    QJsonObject jsonObject;  
    // jsonObject["id"] = QString::number(faceInfo.face_id); // 假设face_id作为id  
    jsonObject["name"] = QString(faceInfo.name);  
    jsonObject["face"] =  QString(faceInfo.imagehttp);
    jsonObject["idCard"] = QString(faceInfo.idCard);    
    jsonObject["specialOperationCertificate"] = QString(faceInfo.specialOperationCertificate);
    jsonObject["gender"] = QString::number(faceInfo.gender);  
    jsonObject["phone"] = QString(faceInfo.phone);  
  
    return jsonObject;  
}  

void MqttApi::setMainWidget(MainWidget* widget){
    m_mainWidgetPtr = widget;
}

/*请求人脸库*/
void MqttApi::handleType14020400(QJsonObject &payload, QString &type) {  

    type = "24000400"; 
    int count = 3000;
    FACE_INFO_S *face_info_array = database_get_data(&count);  
    if (face_info_array== NULL) {  

        free_face_info_array(face_info_array, count);  
    }
    QJsonArray faceDataArray;  
    for (int i=0;i<count;i++) {  
        QJsonObject faceDataObj = convertFaceInfoToJsonObject(face_info_array[i]);  
        faceDataArray.append(faceDataObj);
        qDebug()<<"faceDataObj : "<<faceDataObj<<endl; 
    }  
  
    QJsonObject payloadObj;  
    payloadObj["faceData"] = faceDataArray;  
    payload = payloadObj; 
  
}

/*请求人脸配置*/
void MqttApi::handleType14000300(QJsonObject &payload, QString &type) {  

    type = "14000300";
    QFile file("/userdata/faceconfig.json");
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qWarning("Cannot open file for reading.");
        return;
    }

    QTextStream in(&file);
    QString content = in.readAll();
    file.close();

    QJsonParseError parseError;
    QJsonDocument jsonDoc = QJsonDocument::fromJson(content.toUtf8(), &parseError);

    if (parseError.error != QJsonParseError::NoError) {
        qWarning() << "JSON parse error:" << parseError.errorString();
        return;
    }

    if (!jsonDoc.isObject()) {
        qWarning() << "JSON document is not an object";
        return;
    }

    // 直接将解析后的对象赋值给 payload
    payload = jsonDoc.object();
  
}

QString MqttApi::idcardcomparedb(const QStringList& nidcard){
    QString jsonString;
    QJsonDocument doc;
    int count = 3000;
    FACE_INFO_S *face_info_array = database_get_data(&count);  
    if (face_info_array== NULL) {  

        free_face_info_array(face_info_array, count);  
    }
    QJsonArray faceDataArray;  
    for (int i=0;i<count;i++) {  
        QJsonObject faceDataObj = convertFaceInfoToJsonObject(face_info_array[i]);  
        faceDataArray.append(faceDataObj);  
    }  
  
    QJsonObject payloadObj;  
    payloadObj["faceData"] = faceDataArray;

    
    QJsonDocument responseDoc(payloadObj);  
    jsonString = responseDoc.toJson(QJsonDocument::Compact);  
    for(int i=0;i<nidcard.size();i++){   
        if(jsonString.contains(nidcard[i])){
            return "reoeatedicard";        
        }
    }
     return "comparepass";
}


/*下发人脸识别相关配置*/
void MqttApi::handleType13020300(QJsonObject &payload, QString &type) { 
    type = "13000300";
    
    QJsonObject payloadObject = payload["payload"].toObject();
    // 读取文件中的现有配置
    QFile file("/userdata/faceconfig.json");
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qWarning("Cannot open file for reading.");
        return;
    }

    QTextStream in(&file);
    QString content = in.readAll();
    file.close();

    QJsonParseError parseError;
    QJsonDocument jsonDoc = QJsonDocument::fromJson(content.toUtf8(), &parseError);

    if (parseError.error != QJsonParseError::NoError) {
        qWarning() << "JSON parse error:" << parseError.errorString();
        return;
    }

    if (!jsonDoc.isObject()) {
        qWarning() << "JSON document is not an object";
        return;
    }

    QJsonObject existingConfig = jsonDoc.object();

    // 更新配置
    QJsonObject updatedConfig;

        // authExpire
    if (payloadObject.contains("authExpire")) {
        double authExpire = payloadObject["authExpire"].toDouble();
        if (authExpire >= 1 && authExpire <= 999) {
            updatedConfig["authExpire"] = authExpire;
        } else {
            type = "13000300vaulefail";
            qDebug() << "Invalid authExpire value:" << authExpire;
            return;  // authExpire 值不在有效范围内，返回
        }
    } else {
        updatedConfig["authExpire"] = existingConfig["authExpire"].toDouble();
    }


    // attendanceSettingSwitch
    if (payloadObject.contains("attendanceSettingSwitch")) {
        updatedConfig["attendanceSettingSwitch"] = payloadObject["attendanceSettingSwitch"].toInt();
    } else {
        updatedConfig["attendanceSettingSwitch"] = existingConfig["attendanceSettingSwitch"].toInt();
    }

    // faceAlgValue
    if (payloadObject.contains("faceAlgValue")) {
        updatedConfig["faceAlgValue"] = payloadObject["faceAlgValue"].toInt();
    } else {
        updatedConfig["faceAlgValue"] = existingConfig["faceAlgValue"].toInt();
    }

    // isBioassay
    if (payloadObject.contains("isBioassay")) {
        updatedConfig["isBioassay"] = payloadObject["isBioassay"].toInt();
    } else {
        updatedConfig["isBioassay"] = existingConfig["isBioassay"].toInt();
    }

    // 将更新后的配置写回文件
    QJsonDocument doc(updatedConfig);
    QString jsontxt = doc.toJson(QJsonDocument::Indented);

    if (!file.open(QIODevice::WriteOnly)) {
        qWarning("Cannot open file for writing.");
        return;
    }

    QTextStream out(&file);
    out << jsontxt;
    file.close();

    qDebug() << "Updated config:" << jsontxt;

    // type = "13000300";
    // if (!payload.contains("payload")) {
    //     type = "13000300jsonerror";
    //     qDebug() << "No data array in payload!";
    //     return;
    // } 
    // QJsonValue payloadValue = payload["payload"];
    // QJsonObject payloadObj = payloadValue.toObject();
    // int faceRecogSwitch = payloadObj["attendanceSettingSwitch"].toInt();  
    // double authExpire = payloadObj["authExpire"].toDouble();      
    // int faceAlgValue = payloadObj["faceAlgValue"].toInt(); 
    // int isBioassay = payloadObj["isBioassay"].toInt();
    // qDebug() << "attendanceSettingSwitch:" << faceRecogSwitch;  
    // qDebug() << "authExpire:" << authExpire;  
    // qDebug() << "faceAlgValue:" << faceAlgValue;      
    // qDebug() << "isBioassay:" << isBioassay;

    // QString jsontxt = "{\"attendanceSettingSwitch\":"+QString::number(faceRecogSwitch)+",\"authExpire\":"+QString::number(authExpire)+",\"faceAlgValue\":"+QString::number(faceAlgValue)+",\"isBioassay\":"+QString::number(isBioassay)+"}";
    // qDebug() << "init attendanceSettingSwitch:" << faceRecogSwitch;  
    // qDebug() << "init authExpire:" << authExpire;  
    // qDebug() << "init faceAlgValue:" << faceAlgValue;      
    // qDebug() << "init isBioassay:" << isBioassay;
    // qDebug() << "jsontxt : "<< jsontxt <<endl;
    // QFile file("/userdata/faceconfig.json");
    // if (!file.open(QIODevice::WriteOnly)) {
    //     qWarning("Cannot open file for writing.");
    //     return;
    // }
    
    // QTextStream out(&file);
    // out << jsontxt;
    
    // file.close();
}
//增加人脸信息
void MqttApi::handleType11020400(QJsonObject &payload, QString &type) {  
    type = "11000400"; 
    QTime startTime = QTime::currentTime();

    // 从 payload 中提取出一个数组
    if (!payload.contains("payload")) {
        type = "11000400jsonerror";
        qDebug() << "No data array in payload!";
        return;
    }
    QStringList idcard = parseIdCard(payload);
    if(idcard.isEmpty()){
        type = "11000400parmarmiss";
        qDebug() << "parama value miss in payload!";
        return;
    }
    else if(idcard[0]=="Duplicate"){
        type = "11000400Duplicate";
        qDebug() << "Duplicate in database!";
        return;
    }
    QString ibool = idcardcomparedb(idcard);
    if(ibool!="comparepass"){
        type=type+ibool;
        return;
    }
    QJsonObject jsonObj = payload["payload"].toObject();

        // 提取每个人脸的字段
        QString name = jsonObj["name"].toString();  
        QString faceUrl = jsonObj["face"].toString();  
        QString idCard = jsonObj["idCard"].toString(); // 假设 idCard 被错误地存储为整数，我们将其转换为字符串  
        QString phone = jsonObj["phone"].toString(); // 将 phone 存储为 long long 类型，以容纳更大的数字  
        QString specialOperationCertificate = jsonObj["specialOperationCertificate"].toString(); // 同样处理特殊操作证书编号  
        int gender = jsonObj["gender"].toInt(); //1-男 2-女
        
        qDebug() << "Name:" << name;  
        qDebug() << "Face URL:" << faceUrl;  
        qDebug() << "ID Card:" << idCard;  
        qDebug() << "Phone:" << phone;  
        qDebug() << "Special Operation Certificate:" << specialOperationCertificate;  

        qDebug() << "faceUrl : " <<faceUrl<< endl;
        QString imagepath ;
        if(faceUrl.contains("jpg")||faceUrl.contains("jpeg")){
             imagepath = QString("/userdata/Image/face/%1.jpg").arg(idCard);
        }
        else if(faceUrl.contains("bmp")){
             imagepath = QString("/userdata/Image/face/%1.jpg").arg(idCard);
        }
        else if(faceUrl.contains("png")){
             imagepath = QString("/userdata/Image/face/%1.jpg").arg(idCard);
        }
        else{
            type=type+"downloadfail";
            return;
        }
        
        QTime endTime = QTime::currentTime();  
        int elapsedMilliseconds = startTime.msecsTo(endTime);  
        qDebug() << "开始执行->开始下载:" << elapsedMilliseconds << "ms"; 

        // 下载人脸图片
        int ret = downloadImg(faceUrl, imagepath);
        if(ret == -1){
            type=type+"networkfail";
            return;
        }
        else if(ret == -2){
            type=type+"jpgfail";
            return;
        }
        else if(ret!=0){
            type=type+"downloadfail";
            return;
        }
        QTime downloadTime = QTime::currentTime();  
        elapsedMilliseconds = endTime.msecsTo(downloadTime);  
        qDebug() << "开始下载->完成下载:" << elapsedMilliseconds << "ms"; 

        qDebug() << "downloadImg code:" << ret<<endl; 
        qDebug() << "imagepath:" << imagepath<<endl;  
        
        // 获取新的 face_id
        int face_id = database_get_user_name_id();

        QTime dbTime = QTime::currentTime();  
        elapsedMilliseconds = downloadTime.msecsTo(dbTime);  
        qDebug() << "完成下载->调用数据库完成:" << elapsedMilliseconds << "ms"; 

        // 填充到 face_info_array 中
        face_info_array[face_count].face_id = face_id;
        memcpy(face_info_array[face_count].name, name.toUtf8().data(), 512);
        memcpy(face_info_array[face_count].idCard, idCard.toUtf8().data(), 512);
        memcpy(face_info_array[face_count].phone, phone.toUtf8().data(), 512);
        memcpy(face_info_array[face_count].specialOperationCertificate, specialOperationCertificate.toUtf8().data(), 512);
        memcpy(face_info_array[face_count].imagepath, imagepath.toUtf8().data(), 512);
        memcpy(face_info_array[face_count].imagehttp, faceUrl.toUtf8().data(), 512);
        memcpy(face_info_array[face_count].regTime, getCurrentTime().toUtf8().data(), 512);
        face_info_array[face_count].gender = gender;

        
        // 触发新增人脸的信号
        if(m_mainWidgetPtr){
            QString facemsg = m_mainWidgetPtr->callalotable(imagepath);
            if(facemsg!="true"){
                if(facemsg.contains("face")){
                    type=type+"noface";
                }
                else{
                    type=type+"umlitepeople";
                }
                return;
            }
        }
        // 插入到数据库
        ret = database_insert(face_info_array[face_count]);
        qDebug() << "insert DB code:" << ret<<endl;  
        
        QTime insertdbTime = QTime::currentTime();  
        elapsedMilliseconds = dbTime.msecsTo(insertdbTime);  
        qDebug() << "调用数据库完成->插入数据库完成:" << elapsedMilliseconds << "ms"; 
        //emit AddNewFacePhotoForVisitor(imagepath);
        
        // 增加计数器
        face_count++;

    QTime facelistupdateTime = QTime::currentTime();  
    elapsedMilliseconds = insertdbTime.msecsTo(facelistupdateTime);  
    qDebug() << "插入数据库完成->更新人脸列表完成:" << elapsedMilliseconds << "ms"; 
    // 更新人脸列表
    //facelistupdate();  
    QTime faceTime = QTime::currentTime();  
    elapsedMilliseconds = facelistupdateTime.msecsTo(faceTime);  
    qDebug() << "插入完成->更新列表:" << elapsedMilliseconds << "ms"; 
}

//批量新增人脸信息
void MqttApi::handleType11000410(QJsonObject &payload, QString &type) {  
    type = "11000410"; 

    // 从 payload 中提取出一个数组
    if (!payload.contains("payload") || !payload["payload"].isArray()) {
        type = "11000410jsonerror";
        qDebug() << "No data array in payload!";
        return;
    }
    
    QStringList idcard = parseIdCard(payload);
    if(idcard.isEmpty()){
        type = "11000410parmarmiss";
        qDebug() << "parama value miss in payload!";
        return;
    }
    else if(idcard[0]=="Duplicate"){
        type = "11000410Duplicate";
        qDebug() << "Duplicate in database!";
        return;
    }

    QString ibool = idcardcomparedb(idcard);
    if(ibool!="comparepass"){
        type=type+ibool;
        return;
    }
    QJsonArray dataArray = payload["payload"].toArray();

    // 遍历数组中的每个元素（每个元素都是一个 QJsonObject）
    for (const QJsonValue &value : dataArray) {
        if (value.isObject()) {
            QJsonObject jsonObj = value.toObject();

            // 提取每个人脸的字段
            QString name = jsonObj["name"].toString();  
            QString faceUrl = jsonObj["face"].toString();  
            QString idCard = jsonObj["idCard"].toString(); // 假设 idCard 被错误地存储为整数，我们将其转换为字符串  
            QString phone = jsonObj["phone"].toString(); // 将 phone 存储为 long long 类型，以容纳更大的数字  
            QString specialOperationCertificate = jsonObj["specialOperationCertificate"].toString(); // 同样处理特殊操作证书编号  
            int gender = jsonObj["gender"].toInt(); //1-男 2-女
            
            qDebug() << "Name:" << name;  
            qDebug() << "Face URL:" << faceUrl;  
            qDebug() << "ID Card:" << idCard;  
            qDebug() << "Phone:" << phone;  
            qDebug() << "Special Operation Certificate:" << specialOperationCertificate;  

            qDebug() << "faceUrl : " <<faceUrl<< endl;
            QString imagepath;
            if(faceUrl.contains("jpg") || faceUrl.contains("jpeg")){
                 imagepath = QString("/userdata/Image/face/%1.jpg").arg(idCard);
            }
            else if(faceUrl.contains("bmp")){
                 imagepath = QString("/userdata/Image/face/%1.jpg").arg(idCard);
            }
            else if(faceUrl.contains("png")){
                 imagepath = QString("/userdata/Image/face/%1.jpg").arg(idCard);
            }
            else{
                type=type+"downloadfail";
                return;
            }
            // 下载人脸图片
            int ret = downloadImg(faceUrl, imagepath);
            if(ret == -1){
                type=type+"networkfail";
                return;
            }
            else if(ret == -2){
                type=type+"jpgfail";
                return;
            }
            else if(ret!=0){
                type=type+"downloadfail";
                return;
            }
            qDebug() << "all downloadImg code:" << ret<<endl; 
            qDebug() << "all imagepath:" << imagepath<<endl;  

            // 获取新的 face_id
            int face_id = database_get_user_name_id();

            // 填充到 face_info_array 中
            face_info_array[face_count].face_id = face_id;
            memcpy(face_info_array[face_count].name, name.toUtf8().data(), 512);
            memcpy(face_info_array[face_count].idCard, idCard.toUtf8().data(), 512);
            memcpy(face_info_array[face_count].phone, phone.toUtf8().data(), 512);
            memcpy(face_info_array[face_count].specialOperationCertificate, specialOperationCertificate.toUtf8().data(), 512);
            memcpy(face_info_array[face_count].imagepath, imagepath.toUtf8().data(), 512);
            memcpy(face_info_array[face_count].imagehttp, faceUrl.toUtf8().data(), 512);
            memcpy(face_info_array[face_count].regTime, getCurrentTime().toUtf8().data(), 512);
            face_info_array[face_count].gender = gender;
            // 触发新增人脸的信号
            //emit AddNewFacePhotoForVisitor(imagepath);
            
            // 触发新增人脸的信号
            if(m_mainWidgetPtr){
                QString facemsg = m_mainWidgetPtr->callalotable(imagepath);
                qDebug() << "facemsg:" << facemsg<<endl; 
                if(facemsg!="true"){
                    if(facemsg.contains("face")){
                        type=type+"noface";
                    }
                    else{
                        type=type+"umlitepeople";
                    }
                    qDebug()<<"删除数据库中问题人脸数据"<<endl;
                    database_delete(idCard.toUtf8().data());
                    return;
                }
            }
            // 插入到数据库
            ret = database_insert(face_info_array[face_count]);
            qDebug() << "insert DB code:" << ret<<endl;  

            qDebug() << "face_count++:"<<endl; 
            // 增加计数器
            face_count++;
        }     
    }

    // 更新人脸列表
    qDebug() << "facelistupdate++S"<<endl; 
    //facelistupdate();
    qDebug() << "facelistupdate++E"<<endl; 
}


//删除人脸信息
void MqttApi::handleType12020400(QJsonObject &payload, QString &type) {  
    type = "12000400";
    QStringList idcard = parseIdCard(payload);
    if(idcard.isEmpty()){
        type = "12000400parmarmiss";
        qDebug() << "parama value miss in payload!";
        return;
    }
    QString ibool = idcardcomparedb(idcard);
    qDebug()<<"deletdate date ibool:"<<ibool<<endl;
    if(ibool=="comparepass"){
        type=type+ibool;
        return;
    }
    QJsonObject payloadObject; 
    payload = payloadObject;
    QString idCard = idcard[0]; // 假设 idCard 被错误地存储为整数，我们将其转换为字符串  
    qDebug() << "ID Card:" << idCard;  
    database_delete(idCard.toUtf8().data());
    for(int i=0;i<3000;i++)
    {
        if(face_info_array[i].idCard!= NULL)
        {
            QString idCard1 = QString(face_info_array[i].idCard);
            if(idCard == idCard1)
            {
                memset(face_info_array[face_count].idCard, 0x00,512);
                memset(face_info_array[face_count].name, 0x00, 512);
                emit deleteFaceForVisitor(idCard);
            }
        }
    }
    //facelistupdate();

}
//更新人脸信息
void MqttApi::handleType13020400(QJsonObject &payload, QString &type) {  
    type = "13000400"; 
    QStringList idcard = parseIdCard(payload);
    if(idcard.isEmpty()){
        type = "13000400parmarmiss";
        qDebug() << "parama value miss in payload!";
        return;
    }
    QJsonObject payloadObject1 = payload["payload"].toObject();
    QString name = payloadObject1["name"].toString(); 
    QString genderstr = payloadObject1["gender"].toString();//1-男 2-女   
    QString faceUrl = payloadObject1["face"].toString();  
    QString idCard = payloadObject1["idCard"].toString(); // 假设 idCard 被错误地存储为整数，我们将其转换为字符串  
    QString phone = payloadObject1["phone"].toString(); // 将 phone 存储为 long long 类型，以容纳更大的数字  
    QString specialOperationCertificate = payloadObject1["specialOperationCertificate"].toString(); // 同样处理特殊操作证书编号    
    int gender = genderstr.toInt(); //1-男 2-女
    QString ibool = idcardcomparedb(idcard);
    if(ibool!="reoeatedicard"){
        type=type+ibool;
        return;
    }
    qDebug() << "Name:" << name;  
    qDebug() << "gender:" << gender;  
    qDebug() << "Face URL:" << faceUrl;  
    qDebug() << "ID Card:" << idCard;  
    qDebug() << "Phone:" << phone;  
    qDebug() << "Special Operation Certificate:" << specialOperationCertificate;  

    QJsonObject payloadObject; 
    payload = payloadObject;
    qDebug() << "ID Card:" << idCard;  
    database_delete(idCard.toUtf8().data());
    qDebug() << "deleteFaceForVisitor start " << endl; 
    for(int i=0;i<3000;i++)
    {
        if(face_info_array[i].idCard!= NULL)
        {
            QString idCard1 = QString(face_info_array[i].idCard);
            if(idCard == idCard1)
            {
                memset(face_info_array[face_count].idCard, 0x00,512);
                memset(face_info_array[face_count].name, 0x00, 512);
                emit deleteFaceForVisitor(idCard);
            }
        }
    }
    qDebug() << "deleteFaceForVisitor finish " << endl;
    qDebug() << "faceUrl : " <<faceUrl<< endl;
    QString imagepath;
    if(faceUrl.contains("jpg")||faceUrl.contains("jpeg")){
         imagepath = QString("/userdata/Image/face/%1.jpg").arg(idCard);
    }
    else if(faceUrl.contains("bmp")){
         imagepath = QString("/userdata/Image/face/%1.jpg").arg(idCard);
    }
    else if(faceUrl.contains("png")){
         imagepath = QString("/userdata/Image/face/%1.jpg").arg(idCard);
    }
    else{
        type=type+"downloadfail";
        return;
    }
    int ret = downloadImg(faceUrl,imagepath);
    if(ret == -1){
        type=type+"networkfail";
        return;
    }
    else if(ret == -2){
        type=type+"jpgfail";
        return;
    }
    else if(ret!=0){
        type=type+"downloadfail";
        return;
    }
    qDebug() << "update downloadImg code:" << ret<<endl; 
    qDebug() << "update imagepath:" << imagepath<<endl;  

    int face_id = database_get_user_name_id();
    qDebug() << "database_get_user_name_id finish " << endl;
    face_info_array[face_count].face_id = face_id;
    memcpy(face_info_array[face_count].name,name.toUtf8().data(),512);
    memcpy(face_info_array[face_count].idCard,idCard.toUtf8().data(),512);
    memcpy(face_info_array[face_count].phone,phone.toUtf8().data(),512);
    memcpy(face_info_array[face_count].specialOperationCertificate,specialOperationCertificate.toUtf8().data(),512);
    memcpy(face_info_array[face_count].imagepath,imagepath.toUtf8().data(),512);
    memcpy(face_info_array[face_count].imagehttp,faceUrl.toUtf8().data(),512);
    memcpy(face_info_array[face_count].regTime,getCurrentTime().toUtf8().data(),512);
    // memcpy(face_info_array[face_count].gender,gender.toUtf8().data(),512);
    //memcpy(face_info_array[face_count].gender,imagepath.toUtf8().data(),512);
    // 触发新增人脸的信号
    if(m_mainWidgetPtr){
        QString facemsg = m_mainWidgetPtr->callalotable(imagepath);
        if(facemsg!="true"){
            if(facemsg.contains("face")){
                type=type+"noface";
            }
            else{
                type=type+"umlitepeople";
            }
            qDebug()<<"删除数据库中问题人脸数据"<<endl;
            database_delete(idCard.toUtf8().data());
            return;
        }
    }
    face_info_array[face_count].gender = gender;
    ret = database_insert(face_info_array[face_count]);
    //emit AddNewFacePhotoForVisitor(imagepath);
    face_count++;
    //facelistupdate();    

    
}
int MqttApi::findfaceinfo(QString idcard) {
    qDebug()<<"findfaceinfo"<<endl;  
    for(int i=0;i<3000;i++)
    {
        if(face_info_array[i].idCard!= NULL)
        {
            QString idCard1 = QString(face_info_array[i].idCard);
            if(idcard == idCard1)
            {
                return i+1;
            }
        }
    }
    return 0;
}

//获取认证有效期
int MqttApi::getpasstime(){
    // 读取文件中的现有配置
    QFile file("/userdata/faceconfig.json");
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qWarning("Cannot open file for reading.");
        return;
    }

    QTextStream in(&file);
    QString content = in.readAll();
    file.close();

    QJsonParseError parseError;
    QJsonDocument jsonDoc = QJsonDocument::fromJson(content.toUtf8(), &parseError);

    if (parseError.error != QJsonParseError::NoError) {
        qWarning() << "JSON parse error:" << parseError.errorString();
        return;
    }

    if (!jsonDoc.isObject()) {
        qWarning() << "JSON document is not an object";
        return;
    }

    QJsonObject existingConfig = jsonDoc.object();
    double authExpire = existingConfig["authExpire"].toDouble();
    int CHECK_IN_INTERVAL = static_cast<int>(authExpire * 60);// 打卡间隔时间（1小时，单位：秒）
    
    return CHECK_IN_INTERVAL;
}

void MqttApi::getfaceinfo(QString idcard, float score) {
    int CHECK_IN_INTERVAL = getpasstime();// 打卡间隔时间（1小时，单位：秒）
    qDebug()<<" CHECK_IN_INTERVAL:"<<CHECK_IN_INTERVAL<<endl; 

    qDebug() << "idcard1:" << idcard; 
    qDebug() << "OnDutyFaceidCard:" << OnDutyFaceidCard;  
    qDebug() << "score:" << score; 

    if (!faceRecogSwitch) {
        qDebug() << "Face recognition is disabled.";
        return;
    }

    // 检查上次打卡时间是否在一小时内
    if (lastCheckInTimeMap.contains(idcard)) {
        QDateTime lastCheckInTime = lastCheckInTimeMap[idcard];
        qint64 secondsSinceLastCheckIn = lastCheckInTime.secsTo(QDateTime::currentDateTime());

        if (secondsSinceLastCheckIn < (CHECK_IN_INTERVAL-300)) {
            qDebug() << "Check-in skipped: Last check-in was" << secondsSinceLastCheckIn << "seconds ago.";
            return; // 一小时内不再触发打卡
        }
    }
    system("aplay /userdata/ringtone/authenticated.wav");
    if (lastCheckInTimeMap.contains(idcard)) {
        lastCheckInTimeMap[idcard] = QDateTime::currentDateTime();//续上有效期
        return; // 一小时内不再触发打卡
    }
    qDebug() << "aplay finish!!!!!!!!!!!!" <<endl;  
    int num = findfaceinfo(idcard);
    qDebug() << "num:" << num;  

    if (num > 0) {  
        QJsonObject payloadObject;  
        
        payloadObject["authType"] = 1; 
        payloadObject["idCard"] = face_info_array[num-1].idCard;      
        payloadObject["name"] = face_info_array[num-1].name;                     
        payloadObject["score"] = score;                      
        payloadObject["authTime"] = getCurrentTime();                    
        payloadObject["face"] = face_info_array[num-1].imagehttp;                     

        if (OnDutyFaceidCard != idcard && !OnDutyFaceidCard.isEmpty()) {
            AfterWorkSlot();
        }

        QJsonDocument responseDoc(payloadObject);  
        QString responseString = responseDoc.toJson(QJsonDocument::Compact);  
        qDebug() << "responseString:" << responseString; 
        qDebug() << "getCurrentTime:" << getCurrentTime(); 

        int ret = demo_send_event_post(dm_handle, "zl.events.driverAttendance", responseString.toUtf8().data());
        qDebug() << "ret:" << ret;

        OnDutyFaceidCard = idcard;
        // this->after_work_timer->start(after_sec * 1000);
        // qDebug() << "after_work_timer sec:" << after_sec;

        // 更新打卡时间
        lastCheckInTimeMap[idcard] = QDateTime::currentDateTime();
        TimeMap = lastCheckInTimeMap;
        qDebug() << "afterWorkWorker->lastCheckInTimeMap size" << lastCheckInTimeMap.size()<<endl;
        qDebug() << "TimeMap size" << TimeMap.size()<<endl;
        qDebug() << "Check-in time updated for idcard:" << idcard;
    } else {
        qDebug() << "No face info found for idcard:" << idcard;
    }
}

void MqttApi::IccidSlot(QString iccidstr)
{
	iccid_m = iccidstr;
}

void MqttApi::AfterWorkSlot()
{
    qDebug() << "AfterWorkSlot";
    // int num1 = findfaceinfo(OnDutyFaceidCard);
    // if(num1)
    // {
    //     QJsonObject payload; 
    //     payload["authType"] = 2; 
    //     payload["idCard"] =  face_info_array[num1-1].idCard;      
    //     payload["name"] =  face_info_array[num1-1].name;                     
    //     payload["score"] =  0;                      
    //     payload["authTime"] = getCurrentTime();                    
    //     payload["face"] = face_info_array[num1-1].imagehttp;                     

    //     QJsonDocument responseDoc(payload);  
    //     QString responseString = responseDoc.toJson(QJsonDocument::Compact);  
    //     qDebug() << "responseString:" << responseString; 
    //     qDebug() << "getCurrentTime:" << getCurrentTime();
    //     demo_send_event_post(dm_handle,"zl.events.driverAttendance",responseString.toUtf8().data());
    //     OnDutyFaceidCard = "";
    // }
    // after_work_timer->stop();
}

void MqttApi::AfterWorkQStringSlot(QString iccard)
{
    qDebug() << "AfterWorkQStringSlot coming id:"<<iccard;
    int num1 = findfaceinfo(iccard);
    if(num1)
    {
        QJsonObject payload; 
        payload["authType"] = 2; 
        payload["idCard"] =  face_info_array[num1-1].idCard;      
        payload["name"] =  face_info_array[num1-1].name;                     
        payload["score"] =  0;                      
        payload["authTime"] = getCurrentTime();                    
        payload["face"] = face_info_array[num1-1].imagehttp;                     

        QJsonDocument responseDoc(payload);  
        QString responseString = responseDoc.toJson(QJsonDocument::Compact);  
        qDebug() << "responseString:" << responseString; 
        qDebug() << "getCurrentTime:" << getCurrentTime();
        demo_send_event_post(dm_handle,"zl.events.driverAttendance",responseString.toUtf8().data());
        iccard = "";
    }
}

void MqttApi::AfterWorkPreSlot()
{
    qDebug() << "AfterWorkPreSlot lastCheckInTimeMap size" << lastCheckInTimeMap.size()<<endl;
    QMapIterator<QString, QDateTime> i(lastCheckInTimeMap);
    if(lastCheckInTimeMap.isEmpty()){
        system("aplay /userdata/ringtone/prefail.wav");  // 替换为你的 WAV 文件路径
        return ;
    }
    while (i.hasNext())
    {
        i.next();
        QString personId = i.key();
        qDebug() << "AfterWorkPreSlot coming id:"<<personId;
        int num1 = findfaceinfo(personId);
        if(num1)
        {
            QJsonObject payload; 
            payload["authType"] = 2; 
            payload["idCard"] =  face_info_array[num1-1].idCard;      
            payload["name"] =  face_info_array[num1-1].name;                     
            payload["score"] =  0;                      
            payload["authTime"] = getCurrentTime();                    
            payload["face"] = face_info_array[num1-1].imagehttp;                     

            QJsonDocument responseDoc(payload);  
            QString responseString = responseDoc.toJson(QJsonDocument::Compact);  
            qDebug() << "responseString:" << responseString; 
            qDebug() << "getCurrentTime:" << getCurrentTime();
            demo_send_event_post(dm_handle,"zl.events.driverAttendance",responseString.toUtf8().data());
            system("aplay /userdata/ringtone/presuccess.wav");  // 替换为你的 WAV 文件路径
                lastCheckInTimeMap.remove(i.key());
        }
    }
    afterWorkWorker->control_relay(0);
}

QString MqttApi::convertImageToBase64(const QString& filePath) {
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        qWarning() <<__LINE__<< " Failed to open file:" << filePath<< ", Error: " << file.errorString();;
        return QString();
    }
 
    QByteArray fileData = file.readAll();
    file.close();
 
    QByteArray base64Data = fileData.toBase64();
    // QString base64String = QString::fromLatin1(base64Data);
    QString base64String = QString(fileData.toBase64());
    return base64String;
}

QJsonObject MqttApi::FaceInfoToJsonObject(const FACE_INFO_S &faceInfo) {  
    QJsonObject jsonObject;  
    jsonObject["id"] = QString::number(faceInfo.face_id); // 假设face_id作为id  
    jsonObject["name"] = QString(faceInfo.name);  
    jsonObject["face"] =  QString(faceInfo.imagehttp);
    jsonObject["idCard"] = QString(faceInfo.idCard);  
    jsonObject["specialOperationCertificate"] = QString(faceInfo.specialOperationCertificate);  
    jsonObject["regTime"] = QString(faceInfo.regTime);  
    jsonObject["faceBase64"] = convertImageToBase64(faceInfo.imagepath);  
    return jsonObject;  
}  
  
void MqttApi::facelistupdate() {  

    int count = 3000;

    QTime facelistupdateTime = QTime::currentTime();
    qDebug() << "开始获取数据库人数"<<endl;  

    FACE_INFO_S *face_info_array = database_get_data(&count); 

    QTime downloadTime = QTime::currentTime();  
    int elapsedMilliseconds = facelistupdateTime.msecsTo(downloadTime);  
    qDebug() << "结束获取数据库人数:" << elapsedMilliseconds << "ms";
     
    if (face_info_array== NULL) {  

        free_face_info_array(face_info_array, count);  
    }

    QTime freeTime = QTime::currentTime();  
     elapsedMilliseconds = downloadTime.msecsTo(freeTime);  
    qDebug() << "结束free数据库:" << elapsedMilliseconds << "ms";

    QJsonArray faceDataArray;  
    for (int i=0;i<count;i++) {  
        QJsonObject faceDataObj = FaceInfoToJsonObject(face_info_array[i]);  
        faceDataArray.append(faceDataObj);  
    }  
    
    QTime jsonTime = QTime::currentTime();  
     elapsedMilliseconds = freeTime.msecsTo(jsonTime);  
    qDebug() << "结束数据库转换json:" << elapsedMilliseconds << "ms";

    QJsonObject payloadObj;  
    payloadObj["faceData"] = faceDataArray;  
    QJsonDocument responseDoc(payloadObj);  
    QString responseString = responseDoc.toJson(QJsonDocument::Compact);
    QString postdata = "{\"driverList\": \""+responseString+"\"}";
    QByteArray byteArray = postdata.toLatin1();  // 转换为 Latin-1 编码
    const char* post_data = byteArray.constData();  // 获取字符数据
    // char post_data[1024000]={0};
    // sprintf(post_data, "{\"driverList\": \"%s\"}", responseString.toUtf8().data());
    demo_send_property_post(dm_handle, post_data);

    QTime postTime = QTime::currentTime();  
     elapsedMilliseconds = jsonTime.msecsTo(postTime);  
    qDebug() << "结束数据库转换json:" << elapsedMilliseconds << "ms";
}

void MqttApi::staticdataupload()
{
    SettingSqlite *sql = Setting::Sql_Get();
    int FaceThreshold = sql->getDBDataForFaceThreshold();
    int LiveSwitch = sql->getDBDataForLivingDetect();

    // 读取文件中的现有配置
    QFile file("/userdata/faceconfig.json");
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qWarning("Cannot open file for reading.");
        return;
    }

    QTextStream in(&file);
    QString content = in.readAll();
    file.close();

    QJsonParseError parseError;
    QJsonDocument jsonDoc = QJsonDocument::fromJson(content.toUtf8(), &parseError);

    if (parseError.error != QJsonParseError::NoError) {
        qWarning() << "JSON parse error:" << parseError.errorString();
        return;
    }

    if (!jsonDoc.isObject()) {
        qWarning() << "JSON document is not an object";
        return;
    }

    QJsonObject existingConfig = jsonDoc.object();

    QJsonObject payloadObj;  
    // payload["faceRecogSwitch"] = this->faceRecogSwitch;                  // 考勤开关 
    payloadObj["specModel"] = specModel;                                 //Iccid
    payloadObj["attendanceSettingSwitch"] = existingConfig["attendanceSettingSwitch"].toInt();                  // 考勤开关  
    payloadObj["authExpire"] = existingConfig["authExpire"].toDouble();                // 认证有效期0.5h  
    payloadObj["faceAlgValue"] = existingConfig["faceAlgValue"].toInt();                    // 人脸阈值      
    payloadObj["isBioassay"] = existingConfig["isBioassay"].toInt();                       // c 
    payloadObj["Iccid"] = iccid_m;                                 //Iccid


    int count = 3000;
    FACE_INFO_S *face_info_array = database_get_data(&count);  
    if (face_info_array== NULL) {  

        free_face_info_array(face_info_array, count);  
    }
    QJsonArray faceDataArray;  
    for (int i=0;i<count;i++) {  
        QJsonObject faceDataObj = convertFaceInfoToJsonObject(face_info_array[i]);  
        faceDataArray.append(faceDataObj);  
    }  
    payloadObj["driverList"] = faceDataArray;  
    qDebug()<< "---------------------------------------"<<endl;
    qDebug()<<"payloadObj ： "<<payloadObj<<endl;

    QJsonObject metadataObj;
    metadataObj["metadata"] = payloadObj;
    qDebug()<< "---------------------------------------"<<endl;
    qDebug()<<"payloadObj ： "<<metadataObj<<endl;

    QJsonDocument responseDoc(metadataObj);  
    QString responseString = responseDoc.toJson(QJsonDocument::Compact);
    qDebug()<< "---------------------------------------"<<endl;
    qDebug()<<"responseString ： "<<responseString<<endl;
    int ret = demo_send_meta_info(dm_handle,responseString.toUtf8().data());
    qDebug()<<"------------return---------------------------------------"<<ret<<endl;
}

void MqttApi::changeiccidupload(QString newiccidc){
    iccid_m = newiccidc;
    staticdataupload();
    qDebug()<<"iccid change uploading !!!"<<endl;
}
void MqttApi::getmsgLable(QString msg,qint64 time){
    qDebug()<<"msg : "<<msg <<" time: "<<time<<endl;
    emit workinfo(msg,time);
}