#ifndef SETTINGSQLITE_H
#define SETTINGSQLITE_H

#include <QDebug>
#include <QMutex>
#include <QObject>
#include <QReadWriteLock>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QSqlQueryModel>
#include <QThread>


#define IDSTR "id"
#define DATASTR "data"


#define SETTINGTABLESTR "settingTable"

#define SCREENBRIGHTNESSSTR "screenBrightness"
#define FILLLIGHTBRIGHTNESSSTR "fillLightBrightness"
#define VOLUMESTR "volume"
#define VOICESWITCHSTR "voiceSwitch"


#define PLATFORMSETTINGTABLESTR "platformSettingTable"
#define PLATFORMDOWNLAORFACEANDVOIPTABLESTR "platformDownloadFaceAndVoipTable"
#define DOWNLAORFACESTR "DownloadFace"
#define PLATFORMVOIPSTR "PlatformVoip"


#define PLATFORMADDRESSSTR "platformAddress"

#define MANUALADDRESSSTR "manualAddress"


#define FACEPARAMSTABLESTR "faceParamsTable"

#define FACERATIOSTR "faceRatio"
#define FACETHRESHOLDSTR "faceThreshold"
#define LIVINGDETECTSTR "livingDetect"
#define PASSDIRECTIONSTR "passDirection"

#define OPENDOORSETPARAMSTABLESTR "opendoorSetParamsTable"

#define OPENDOORTIMESTR "opendoortime"
#define REBOOTTIMESTR "reboottime"
#define OPENDOORWAYSTR "opendoorway"


#define NETWORKSETTINGTABLESTR "networkSettingTable"

#define FOURGSWITCHSTR "fourGSwitch"
#define WIFISWITCHSTR "wifiSwitch"
#define ETHERNETSWITCHSTR "ethernetSwitch"


#define WIFITABLESTR "wifiTable"

#define WIFINAMESTR "wifiName"
#define WIFIPASSWORDSTR "wifiPassword"


#define ETHERNETTABLESTR "ethernetTable"

#define IPADDRESSSTR "ipAddress"
#define SUBNETMASKSTR "subnetMask"
#define DNSSTR "dns"
#define GATEWAYSTR "gateway"

#define TEMMESURETABLESTR  "temMesureTable"
#define TEMMESURESWITCH    "switch"
#define TEMMESUREXPOS      "xpos"
#define TEMMESUREYPOS      "ypos"
#define TEMMESUREXLENGTH   "xlength"
#define TEMMESUREYLENGTH   "ylength"
#define ABNORMITYTABLESTR   "abnormity"
#define MAXTEMPERATURESTR   "maxtemp"
#define MINTEMPERATURESTR   "mintemp"
#define VOICESTR   "tempvoice"

#define PASSTABLESTR "passTable"
#define PASSHEALTHCODE "healthcode"
#define PASSHS "passHS"
#define PASSKY "passKY"
#define PASSHSTIME "passHStime"
#define PASSKYTIME "passKYtime"

#define ZJJPLATFORMSETTINGTABLESTR "zjjplatformSettingTable"




class SettingSqlite : public QObject
{
    Q_OBJECT

public:
    explicit SettingSqlite(QObject *parent = nullptr);

    bool insertDBDataForSystemSetting(const int, const int, const int, const bool);   // 插入系统设置数据
    bool insertDBDataForPlatformSetting(const QString, const QString);   // 插入平台设置数据
    bool insertDBDataForFaceParams(const int, const int, const bool, const bool);  // 插入人脸参数数据
    bool insertDBDataForNetworkSetting(const bool, const bool, const bool);  // 插入网络设置数据
    bool insertDBDataForWifi(const QString, const QString);  // 插入 Wifi 信息数据
    bool insertDBDataForEthernet(const QString, const QString, const QString, const QString);  // 插入以太网信息数据
    bool insertDBDataForTemMesure(const bool, const int, const int, const int, const int, const bool, const float, const float, const int);  // 插入 测温 信息数据
    bool insertDBDataForNFCandOpenDoorParam(const int, const int, const int); //插入读卡和开门设置
    //add by zhonglx start on 22th June
    bool insertDBDataForTemMesureParam(const QString, const int);
    //add by zhonglx end on 22th June
    bool insertDBDataForPassingCondition(const bool, const bool, const bool, const int, const int); //插入通行条件
    //add by lijz start on 2022-6-2

    int getDBDataForSystemSetting(int);  // 获取屏幕亮度/补光灯亮度/音量
    bool getDBDataForVoiceSwitch();  // 获取语音开关状态
    bool getDBDataForPassDirection();  // 获取通行方向
    int getDBDataForFaceRatio();  // 获取人脸占比
    int getDBDataForFaceThreshold();  // 获取人脸阈值
    bool getDBDataForLivingDetect();  // 获取活体检测开关情况
    bool getDBDataForFourGSwitch();  // 获取 4G 开关情况
    bool getDBDataForWifiSwitch();  // 获取 wifi 开关情况
    bool getDBDataForEthernetSwitch();  // 获取以太网开关情况
    QString getDBDataForWifiName();  // 获取 wifi 名
    QString getDBDataForWifiPassword();  // 获取 wifi 密码
    QString getDBDataForIpAddress();  // 获取 IP 地址
    QString getDBDataForSubnetMask();  // 获取子网掩码
    QString getDBDataForDns();  // 获取 DNS
    QString getDBDataForGateway();  // 获取网关
    QString getDBDataForPlatformAddress();  //获取平台地址
    bool isDatabaseExist();    //数据库是否存在

    bool insertDBDataForFordownloadfaceAndPlatformVoip(const int ,const int);   // 插入人脸下发方式、和家固话平台
    int getDBDataFordownloadface();  //获取人脸下发方式
    int getDBDataForPlatformVoip();  //获取和家固话平台

    bool getDBDataForTemMesureSwitch();  // 获取测温开关情况
    bool getDBDataForabnormitySwitch();  // 获取测温开关情况
    int getDBDataForTemMesureXpos();  // 获取测温偏移X坐标
    int getDBDataForTemMesureXlength();  // 获取测温区域X长度
    int getDBDataForTemMesureYpos();  // 获取测温偏移Y坐标
    int getDBDataForTemMesureYlength();  // 获取测温区域Y长度
//add by zhonglx start on 22th June
    float getDBDataForMaxTemperature(); //获取最高通行温度
    float getDBDataForMinTemperature(); //获取最低通行温度
    int getDBDataForTemVoice();  // 获取温度异常语言播报音量
//add by zhonglx end on 22th June
    int getDBDataForOpenDoorTime();  // 获取开门延时
    int getDBDataForRebootTime();  // 获取重启时间
    int getDBDataForOpenDoorWay();  // 获取开门方式

    bool getDBDataForPassingCondition(int type); //获取通行条件 是否判断健康码 核酸 抗原
    int getDBDataForPassingConditiontime(int type);  // 获取通行条件 核酸时间 抗原时间

    bool queryAddIDWithsql(QString tableName, QString sql); //增加某个表字段
    QString getDBmanualaddrDataForPlatformAddress();  //获取手动平台地址

    QString getDBDataForPlatformzjjAddress();
    bool insertDBDataForzjjPlatformSetting(const QString);   // 插入平台设置数据


private:
    QSqlDatabase *settingDatabase;
    QString databaseConnName;
    QMutex mutex;

    void openSettingDB();  // 打开数据库  # 想使用数据库前，必须先调用本函数 #
    void closeSettingDB();  // 关闭数据库  # 需要马上关闭数据库 #

    void createDBTableForSystemSetting();  // 创建保存系统设置的数据表
    void createDBTableForPlatformSetting();  // 创建保存平台设置的数据表
    void createDBTableForFaceParams();  // 创建保存人脸参数的数据表
    bool createDBTableForNetworkSetting();  // 创建保存网络设置的数据表
    void createDBTableForWifi();  // 创建保存 Wifi 信息的数据表
    void createDBTableForEthernet();  // 创建保存以太网信息的数据表
    void createDBTableForTemMesure();  // 创建保存测温信息的数据表

    void createDBTableForOpenDoorParams();  // 创建保存开门参数的数据表

    void createDBTableForFordownloadfaceAndPlatformVoip();  // 创建人脸下发方式、和家固话平台的数据表
    void createDBTableForPassingCondition(); //创建通行条件的数据表

    void createDBTableForzjjPlatformSetting();  // 创建保存平台设置的数据表
};

#endif // SETTINGSQLITE_H
