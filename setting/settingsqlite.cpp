#include "settingsqlite.h"
#include "setting.h"

SettingSqlite::SettingSqlite(QObject *parent) :QObject(parent)
{
    databaseConnName = "";
}

/**
 * @brief 1.设置数据库信息
 *        2.打开数据库
 */
void SettingSqlite::openSettingDB()
{
    mutex.lock();
    // qDebug() << "open settings database";
    if(nullptr == settingDatabase)
    {
        settingDatabase = new QSqlDatabase(QSqlDatabase::addDatabase("QSQLITE", "settingDBConn"));  // 添加 Sqlite 数据库引擎
        settingDatabase->setHostName("F2L");  // 设置主机名
        settingDatabase->setDatabaseName("/userdata/Database/settings/settingData.db");  // 设置数据库  # 记得在设备上相应的地方创建 "setting" 目录，否则会创建数据库失败 #
        settingDatabase->setUserName("telpoDB");  // 设置用户名
        settingDatabase->setPassword("86337898");  // 设置密码
    }
    
    if (!settingDatabase->open()) {  // 打开数据库
        qDebug() << "Error : Failed to connect to settings database!" << settingDatabase->lastError();
    }
}

/**
 * @brief 关闭数据库，在使用完数据库之后执行
 */
void SettingSqlite::closeSettingDB()
{
    if (nullptr == settingDatabase) {
        return;
    }

    // 移除数据库连接
    databaseConnName = settingDatabase->connectionName();

    // 关闭数据库
    settingDatabase->close();
    // qDebug() << "close setting database";

    //@by chenkf
    delete settingDatabase;
    settingDatabase = nullptr;

    QSqlDatabase::removeDatabase(databaseConnName);
    //@

    mutex.unlock();
}

/**
 *  @brief 判断 数据表(table) 是否已经存在
 */

bool SettingSqlite::isDatabaseExist()
{
    return createDBTableForNetworkSetting();
}

/**
 * @brief 创建保存系统设置的数据表
 */
void SettingSqlite::createDBTableForSystemSetting()
{
    openSettingDB();  // 启动数据库

    QSqlQuery query(*settingDatabase);

    // 判断 数据表(table) 是否已经存在
    query.exec(QString("select count(*) from sqlite_master where type='table' and name='%1'")
               .arg(QString(SETTINGTABLESTR)));
    if (query.next()) {
        if (query.value(0).toInt() == 0) {  // 表不存在
            qDebug() << "setting table " << QString(SETTINGTABLESTR) << "doesn't exist!";
        } else {  // 表存在
            // qDebug() << "setting table " << QString(SETTINGTABLESTR) << "exists!";

            closeSettingDB();  // 关闭数据库
            return;
        }
    }

    // 创建数据库表 settingTable
    QString createTableSql = QString("create table %1(%2 varchar primary key, %3 int, %4 int, %5 int, %6 bool)")
                                     .arg(QString(SETTINGTABLESTR), QString(IDSTR),
                                     QString(SCREENBRIGHTNESSSTR), QString(FILLLIGHTBRIGHTNESSSTR),
                                     QString(VOLUMESTR), QString(VOICESWITCHSTR));
    if (!query.exec(createTableSql)) {
        qDebug() << "create setting table failed!";
    } else {
        qDebug() << "setting table created successfully!";
    }
//    system("aplay /userdata/ringtone/opendoorsucess.wav");
    closeSettingDB();   // 关闭数据库

}

/**
 * @brief 创建保存平台设置的数据表
 */
void SettingSqlite::createDBTableForPlatformSetting()
{
    openSettingDB();  // 启动数据库

    QSqlQuery query(*settingDatabase);

    // 判断 数据表(table) 是否已经存在
    query.exec(QString("select count(*) from sqlite_master where type='table' and name='%1'")
               .arg(QString(PLATFORMSETTINGTABLESTR)));
    if (query.next()) {
        if (query.value(0).toInt() == 0) {  // 表不存在
            qDebug() << "setting table " << QString(PLATFORMSETTINGTABLESTR) << "doesn't exist!";
        } else {  // 表存在
            // qDebug() << "setting table " << QString(PLATFORMSETTINGTABLESTR) << "exists!";

            closeSettingDB();  // 关闭数据库
            return;
        }
    }

    // 创建数据库表 platformSettingTable
    QString createTableSql = QString("create table %1(%2 varchar primary key, %3 varchar, %4 varchar)")
                                     .arg(QString(PLATFORMSETTINGTABLESTR), QString(IDSTR),
                                     QString(PLATFORMADDRESSSTR), QString(MANUALADDRESSSTR));
    if (!query.exec(createTableSql)) {
        qDebug() << "create setting table failed!";
    } else {
        qDebug() << "setting table created successfully!";
    }

    closeSettingDB();   // 关闭数据库
}

/**
 * @brief 创建保存人脸参数的数据表
 */
void SettingSqlite::createDBTableForFaceParams()
{
    openSettingDB();  // 启动数据库

    QSqlQuery query(*settingDatabase);

    // 判断 数据表(table) 是否已经存在
    query.exec(QString("select count(*) from sqlite_master where type='table' and name='%1'")
               .arg(QString(FACEPARAMSTABLESTR)));
    if (query.next()) {
        if (query.value(0).toInt() == 0) {  // 表不存在
            qDebug() << "setting table " << QString(FACEPARAMSTABLESTR) << "doesn't exist!";
        } else {  // 表存在
            // qDebug() << "setting table " << QString(FACEPARAMSTABLESTR) << "exists!";

            closeSettingDB();  // 关闭数据库
            return;
        }
    }

    // 创建数据库表 faceParamsTable
    QString createTableSql = QString("create table %1(%2 varchar primary key, %3 int, %4 int, %5 bool, %6 bool)")
                                     .arg(QString(FACEPARAMSTABLESTR), QString(IDSTR),
                                     QString(FACERATIOSTR), QString(FACETHRESHOLDSTR), QString(LIVINGDETECTSTR),
                                     QString(PASSDIRECTIONSTR));
    if (!query.exec(createTableSql)) {
        qDebug() << "create setting table failed!";
    } else {
        // qDebug() << "setting table created successfully!";
    }

    closeSettingDB();   // 关闭数据库
}

/**
 * @brief 创建保存网络设置的数据表
 */
bool SettingSqlite::createDBTableForNetworkSetting()
{
    bool ret = false;
    openSettingDB();  // 启动数据库

    QSqlQuery query(*settingDatabase);

    // 判断 数据表(table) 是否已经存在
    query.exec(QString("select count(*) from sqlite_master where type='table' and name='%1'")
               .arg(QString(NETWORKSETTINGTABLESTR)));
    if (query.next()) {
        if (query.value(0).toInt() == 0) {  // 表不存在
            qDebug() << "setting table " << QString(NETWORKSETTINGTABLESTR) << "doesn't exist!";
        } else {  // 表存在
            // qDebug() << "setting table " << QString(NETWORKSETTINGTABLESTR) << "exists!";

            closeSettingDB();  // 关闭数据库
            return true;
        }
    }

    // 创建数据库表 faceParamsTable
    QString createTableSql = QString("create table %1(%2 varchar primary key, %3 bool, %4 bool, %5 bool)")
                                     .arg(QString(NETWORKSETTINGTABLESTR), QString(IDSTR),
                                     QString(FOURGSWITCHSTR), QString(WIFISWITCHSTR), QString(ETHERNETSWITCHSTR));
    if (!query.exec(createTableSql)) {
        qDebug() << "create setting table failed!";
    } else {
        // qDebug() << "setting table created successfully!";
    }

    closeSettingDB();   // 关闭数据库
    return ret;
}

/**
 * @brief 创建保存 Wifi 信息的数据表
 */
void SettingSqlite::createDBTableForWifi()
{
    openSettingDB();  // 启动数据库

    QSqlQuery query(*settingDatabase);

    // 判断 数据表(table) 是否已经存在
    query.exec(QString("select count(*) from sqlite_master where type='table' and name='%1'")
               .arg(QString(WIFITABLESTR)));
    if (query.next()) {
        if (query.value(0).toInt() == 0) {  // 表不存在
            qDebug() << "setting table " << QString(WIFITABLESTR) << "doesn't exist!";
        } else {  // 表存在
            // qDebug() << "setting table " << QString(WIFITABLESTR) << "exists!";

            closeSettingDB();  // 关闭数据库
            return;
        }
    }

    // 创建数据库表 faceParamsTable
    QString createTableSql = QString("create table %1(%2 varchar primary key, %3 varchar, %4 varchar)")
                                     .arg(QString(WIFITABLESTR), QString(IDSTR),
                                     QString(WIFINAMESTR), QString(WIFIPASSWORDSTR));
    if (!query.exec(createTableSql)) {
        qDebug() << "create setting table failed!";
    } else {
        qDebug() << "setting table created successfully!";
    }

    closeSettingDB();   // 关闭数据库
}

/**
 * @brief 创建保存以太网信息的数据表
 */
void SettingSqlite::createDBTableForEthernet()
{
    openSettingDB();  // 启动数据库

    QSqlQuery query(*settingDatabase);

    // 判断 数据表(table) 是否已经存在
    query.exec(QString("select count(*) from sqlite_master where type='table' and name='%1'")
               .arg(QString(ETHERNETTABLESTR)));
    if (query.next()) {
        if (query.value(0).toInt() == 0) {  // 表不存在
            qDebug() << "setting table " << QString(ETHERNETTABLESTR) << "doesn't exist!";
        } else {  // 表存在
            // qDebug() << "setting table " << QString(ETHERNETTABLESTR) << "exists!";

            closeSettingDB();  // 关闭数据库
            return;
        }
    }

    // 创建数据库表 faceParamsTable
    QString createTableSql = QString("create table %1(%2 varchar primary key, %3 varchar, %4 varchar, %5 varchar, %6 varchar)")
                                     .arg(QString(ETHERNETTABLESTR), QString(IDSTR),
                                     QString(IPADDRESSSTR), QString(SUBNETMASKSTR), QString(DNSSTR), QString(GATEWAYSTR));
    if (!query.exec(createTableSql)) {
        qDebug() << "create setting table failed!";
    } else {
        qDebug() << "setting table created successfully!";
    }

    closeSettingDB();   // 关闭数据库
}

/**
 * @brief 创建保存测温信息的数据表
 */
void SettingSqlite::createDBTableForTemMesure()
{
    openSettingDB();  // 启动数据库

    QSqlQuery query(*settingDatabase);

    // 判断 数据表(table) 是否已经存在
    query.exec(QString("select count(*) from sqlite_master where type='table' and name='%1'")
               .arg(QString(TEMMESURETABLESTR)));
    if (query.next()) {
        if (query.value(0).toInt() == 0) {  // 表不存在
            qDebug() << "DBTableForTemMesure table " << QString(TEMMESURETABLESTR) << "doesn't exist!";
        } else {  // 表存在
            // qDebug() << "setting table " << QString(TEMMESURETABLESTR) << "exists!";

            closeSettingDB();  // 关闭数据库
            return;
        }
    }

    // 创建数据库表 faceParamsTable
    QString createTableSql = QString("create table %1(%2 varchar primary key, %3 bool, %4 int, %5 int, %6 int, %7 int, %8 bool, %9 float, %10 float, %11 int)")
                                     .arg(QString(TEMMESURETABLESTR), QString(IDSTR), 
                                     QString(TEMMESURESWITCH),
                                     QString(TEMMESUREXPOS), QString(TEMMESUREXLENGTH), 
                                     QString(TEMMESUREYPOS), QString(TEMMESUREYLENGTH),QString(ABNORMITYTABLESTR))
                                     .arg(QString(MAXTEMPERATURESTR),QString(MINTEMPERATURESTR),QString(VOICESTR));
    if (!query.exec(createTableSql)) {
        qDebug() << "create DBTableForTemMesure table failed!";
    } else {
        qDebug() << "DBTableForTemMesure table created successfully!";
    }

    closeSettingDB();   // 关闭数据库
}

void SettingSqlite::createDBTableForOpenDoorParams()
{
    openSettingDB();  // 启动数据库

    QSqlQuery query(*settingDatabase);

    // 判断 数据表(table) 是否已经存在
    query.exec(QString("select count(*) from sqlite_master where type='table' and name='%1'")
               .arg(QString(OPENDOORSETPARAMSTABLESTR)));
    if (query.next()) {
        if (query.value(0).toInt() == 0) {  // 表不存在
            qDebug() << "setting table " << QString(OPENDOORSETPARAMSTABLESTR) << "doesn't exist!";
        } else {  // 表存在
            // qDebug() << "setting table " << QString(FACEPARAMSTABLESTR) << "exists!";

            closeSettingDB();  // 关闭数据库
            return;
        }
    }

    // 创建数据库表 faceParamsTable
    QString createTableSql = QString("create table %1(%2 varchar primary key, %3 int, %4 int, %5 int)")
                                     .arg(QString(OPENDOORSETPARAMSTABLESTR), QString(IDSTR),
                                     QString(OPENDOORTIMESTR), QString(REBOOTTIMESTR), QString(OPENDOORWAYSTR));
    if (!query.exec(createTableSql)) {
        qDebug() << "create setting table failed!";
    } else {
        // qDebug() << "setting table created successfully!";
    }

    closeSettingDB();   // 关闭数据库
}

/**
 * @brief 创建保存通行条件的数据表
 */
void SettingSqlite::createDBTableForPassingCondition()
{
    openSettingDB();  // 启动数据库

    QSqlQuery query(*settingDatabase);

    // 判断 数据表(table) 是否已经存在
    query.exec(QString("select count(*) from sqlite_master where type='table' and name='%1'")
               .arg(QString(PASSTABLESTR)));
    if (query.next()) {
        if (query.value(0).toInt() == 0) {  // 表不存在
            qDebug() << "DBTableForTemMesure table " << QString(PASSTABLESTR) << "doesn't exist!";
        } else {  // 表存在
            // qDebug() << "setting table " << QString(TEMMESURETABLESTR) << "exists!";

            closeSettingDB();  // 关闭数据库
            return;
        }
    }

    // 创建数据库表 faceParamsTable
    QString createTableSql = QString("create table %1(%2 varchar primary key, %3 bool, %4 bool, %5 bool, %6 int, %7 int)")
                                     .arg(QString(PASSTABLESTR), QString(IDSTR),
                                     QString(PASSHEALTHCODE),
                                     QString(PASSHS), QString(PASSKY),
                                     QString(PASSHSTIME), QString(PASSKYTIME));
    if (!query.exec(createTableSql)) {
        qDebug() << "create DBTableForTemMesure table failed!";
    } else {
        qDebug() << "DBTableForTemMesure table created successfully!";
    }

    closeSettingDB();   // 关闭数据库
}

/**
 * @brief 插入系统设置数据
 */
bool SettingSqlite::insertDBDataForSystemSetting(const int screenBrightness, const int fillLightBrightness,
                                                 const int volume, const bool voiceSwitch)
{
    createDBTableForSystemSetting();
    openSettingDB();  // 启动数据库
    bool result = false;
    
    QSqlQuery query(*settingDatabase);

    // 插入数据
    QString insertDataSql = QString("insert into %1 (%2, %3, %4, %5, %6) values(:id, :screenBrightness, :fillLightBrightness,\
                                    :volume, :voiceSwitch)")
                                    .arg(QString(SETTINGTABLESTR), QString(IDSTR),
                                    QString(SCREENBRIGHTNESSSTR), QString(FILLLIGHTBRIGHTNESSSTR),
                                    QString(VOLUMESTR), QString(VOICESWITCHSTR));
    query.prepare(insertDataSql);
    query.bindValue(":id", QString(DATASTR));
    query.bindValue(":screenBrightness", screenBrightness);
    query.bindValue(":fillLightBrightness", fillLightBrightness);
    query.bindValue(":volume", volume);
    query.bindValue(":voiceSwitch", voiceSwitch);
    if (query.exec()) {
        result =  true;
    } else {
        qDebug() << "insert data failed!";
        // 插入数据失败，先删除当前数据，然后再插入数据
        QString deleteDataSql = QString("delete from %1 where %2 = '%3'")
                                        .arg(QString(SETTINGTABLESTR), QString(IDSTR), QString(DATASTR));
        if (query.exec(deleteDataSql)) {
            query.prepare(insertDataSql);
            query.bindValue(":id", QString(DATASTR));
            query.bindValue(":screenBrightness", screenBrightness);
            query.bindValue(":fillLightBrightness", fillLightBrightness);
            query.bindValue(":volume", volume);
            query.bindValue(":voiceSwitch", voiceSwitch);

            if (query.exec()) {
                // qDebug() << "insert data successed now!";
                result = true;
            } else {
                qDebug() << "insert data failed again!";
                result = false;
            }
        } else {
            qDebug() << "delete data failed!";
            result = false;
        }
    }

    closeSettingDB();  // 关闭数据库
    system("sync &");
    return result;
}

/**
 * @brief 插入平台设置数据
 */
bool SettingSqlite::insertDBDataForPlatformSetting(const QString platformAddress, const QString manualAddress)
{
    createDBTableForPlatformSetting();
    openSettingDB();  // 启动数据库
    bool result = false;

    QSqlQuery query(*settingDatabase);

    // 插入数据
    QString insertDataSql = QString("insert into %1 (%2, %3, %4) values(:id, :platformAddress, :manualAddress)")
                                    .arg(QString(PLATFORMSETTINGTABLESTR), QString(IDSTR),
                                    QString(PLATFORMADDRESSSTR), QString(MANUALADDRESSSTR));
    query.prepare(insertDataSql);
    query.bindValue(":id", QString(DATASTR));
    query.bindValue(":platformAddress", platformAddress);
    query.bindValue(":manualAddress", manualAddress);



    if (query.exec()) {
        result =  true;
    } else {
        qDebug() << "insert data failed!";
        // 插入数据失败，先删除当前数据，然后再插入数据
        QString deleteDataSql = QString("delete from %1 where %2 = '%3'")
                                        .arg(QString(PLATFORMSETTINGTABLESTR), QString(IDSTR), QString(DATASTR));
        if (query.exec(deleteDataSql)) {
            query.prepare(insertDataSql);
            query.bindValue(":id", QString(DATASTR));
            query.bindValue(":platformAddress", platformAddress);
            query.bindValue(":manualAddress", manualAddress);

            if (query.exec()) {
                // qDebug() << "insert data successed now!";
                result = true;
            } else {
                qDebug() << "insert data failed again!";
                result = false;
            }
        } else {
            qDebug() << "delete data failed!";
            result = false;
        }
    }

    closeSettingDB();  // 关闭数据库
    system("sync &");
    return result;
}

/**
 * @brief 插入人脸参数数据
 */
bool SettingSqlite::insertDBDataForFaceParams(const int faceRatio, const int faceThreshold, const bool livingDetect, const bool passDirection)
{
    createDBTableForFaceParams();
    openSettingDB();  // 启动数据库
    bool result = false;

    QSqlQuery query(*settingDatabase);

    // 插入数据
    QString insertDataSql = QString("insert into %1 (%2, %3, %4, %5, %6) values(:id, :faceRatio, :faceThreshold, :livingDetect, :passDirection)")
                                    .arg(QString(FACEPARAMSTABLESTR), QString(IDSTR),
                                    QString(FACERATIOSTR), QString(FACETHRESHOLDSTR), QString(LIVINGDETECTSTR),
                                    QString(PASSDIRECTIONSTR));
    query.prepare(insertDataSql);
    query.bindValue(":id", QString(DATASTR));
    query.bindValue(":faceRatio", faceRatio);
    query.bindValue(":faceThreshold", faceThreshold);
    query.bindValue(":livingDetect", livingDetect);
    query.bindValue(":passDirection", passDirection);

    if (query.exec()) {
        result =  true;
    } else {
        qDebug() << "insert data failed!";
        // 插入数据失败，先删除当前数据，然后再插入数据
        QString deleteDataSql = QString("delete from %1 where %2 = '%3'")
                                        .arg(QString(FACEPARAMSTABLESTR), QString(IDSTR), QString(DATASTR));
        if (query.exec(deleteDataSql)) {
            query.prepare(insertDataSql);
            query.bindValue(":id", QString(DATASTR));
            query.bindValue(":faceRatio", faceRatio);
            query.bindValue(":faceThreshold", faceThreshold);
            query.bindValue(":livingDetect", livingDetect);
            query.bindValue(":passDirection", passDirection);

            if (query.exec()) {
                // qDebug() << "insert data successed now!";
                result = true;
            } else {
                qDebug() << "insert data failed again!";
                result = false;
            }
        } else {
            qDebug() << "delete data failed!";
            result = false;
        }
    }

    closeSettingDB();  // 关闭数据库
    system("sync &");
    return result;
}

/**
 * @brief 插入网络设置数据
 */
bool SettingSqlite::insertDBDataForNetworkSetting(const bool fourGSwitch, const bool wifiSwitch, const bool ethernetSwitch)
{
    createDBTableForNetworkSetting();
    openSettingDB();  // 启动数据库
    bool result = false;

    QSqlQuery query(*settingDatabase);

    // 插入数据
    QString insertDataSql = QString("insert into %1 (%2, %3, %4, %5) values(:id, :fourGSwitch, :wifiSwitch, :ethernetSwitch)")
                                    .arg(QString(NETWORKSETTINGTABLESTR), QString(IDSTR),
                                    QString(FOURGSWITCHSTR), QString(WIFISWITCHSTR), QString(ETHERNETSWITCHSTR));
    query.prepare(insertDataSql);
    query.bindValue(":id", QString(DATASTR));
    query.bindValue(":fourGSwitch", fourGSwitch);
    query.bindValue(":wifiSwitch", wifiSwitch);
    query.bindValue(":ethernetSwitch", ethernetSwitch);

    if (query.exec()) {
        result =  true;
    } else {
        qDebug() << "insert data failed!";
        // 插入数据失败，先删除当前数据，然后再插入数据
        QString deleteDataSql = QString("delete from %1 where %2 = '%3'")
                                        .arg(QString(NETWORKSETTINGTABLESTR), QString(IDSTR), QString(DATASTR));
        if (query.exec(deleteDataSql)) {
            query.prepare(insertDataSql);
            query.bindValue(":id", QString(DATASTR));
            query.bindValue(":fourGSwitch", fourGSwitch);
            query.bindValue(":wifiSwitch", wifiSwitch);
            query.bindValue(":ethernetSwitch", ethernetSwitch);

            if (query.exec()) {
                // qDebug() << "insert data successed now!";
                result = true;
            } else {
                qDebug() << "insert data failed again!";
                result = false;
            }
        } else {
            qDebug() << "delete data failed!";
            result = false;
        }
    }

    closeSettingDB();  // 关闭数据库
    system("sync &");
    return result;
}

/**
 * @brief 插入 Wifi 信息数据
 */
bool SettingSqlite::insertDBDataForWifi(const QString wifiName, const QString wifiPassword)
{
    createDBTableForWifi();
    openSettingDB();  // 启动数据库
    bool result = false;

    QSqlQuery query(*settingDatabase);

    // 插入数据
    QString insertDataSql = QString("insert into %1 (%2, %3, %4) values(:id, :wifiName, :wifiPassword)")
                                    .arg(QString(WIFITABLESTR), QString(IDSTR),
                                    QString(WIFINAMESTR), QString(WIFIPASSWORDSTR));
    query.prepare(insertDataSql);
    query.bindValue(":id", QString(DATASTR));
    query.bindValue(":wifiName", wifiName);
    query.bindValue(":wifiPassword", wifiPassword);

    if (query.exec()) {
        result =  true;
    } else {
        qDebug() << "insert data failed!";
        // 插入数据失败，先删除当前数据，然后再插入数据
        QString deleteDataSql = QString("delete from %1 where %2 = '%3'")
                                        .arg(QString(WIFITABLESTR), QString(IDSTR), QString(DATASTR));
        if (query.exec(deleteDataSql)) {
            query.prepare(insertDataSql);
            query.bindValue(":id", QString(DATASTR));
            query.bindValue(":wifiName", wifiName);
            query.bindValue(":wifiPassword", wifiPassword);

            if (query.exec()) {
                // qDebug() << "insert data successed now!";
                result = true;
            } else {
                qDebug() << "insert data failed again!";
                result = false;
            }
        } else {
            qDebug() << "delete data failed!";
            result = false;
        }
    }

    closeSettingDB();  // 关闭数据库
    system("sync &");
    return result;
}

/**
 * @brief 插入以太网信息数据
 */
bool SettingSqlite::insertDBDataForEthernet(const QString ipAddress, const QString subnetMask, const QString dns, const QString gateway)
{
    createDBTableForEthernet();
    openSettingDB();  // 启动数据库
    bool result = false;

    QSqlQuery query(*settingDatabase);

    // 插入数据
    QString insertDataSql = QString("insert into %1 (%2, %3, %4, %5, %6) values(:id, :ipAddress, :subnetMask, :dns, :gateway)")
                                    .arg(QString(ETHERNETTABLESTR), QString(IDSTR),
                                    QString(IPADDRESSSTR), QString(SUBNETMASKSTR), QString(DNSSTR), QString(GATEWAYSTR));
    query.prepare(insertDataSql);
    query.bindValue(":id", QString(DATASTR));
    query.bindValue(":ipAddress", ipAddress);
    query.bindValue(":subnetMask", subnetMask);
    query.bindValue(":dns", dns);
    query.bindValue(":gateway", gateway);

    if (query.exec()) {
        result =  true;
    } else {
        qDebug() << "insert data failed!";
        // 插入数据失败，先删除当前数据，然后再插入数据
        QString deleteDataSql = QString("delete from %1 where %2 = '%3'")
                                        .arg(QString(ETHERNETTABLESTR), QString(IDSTR), QString(DATASTR));
        if (query.exec(deleteDataSql)) {
            query.prepare(insertDataSql);
            query.bindValue(":id", QString(DATASTR));
            query.bindValue(":ipAddress", ipAddress);
            query.bindValue(":subnetMask", subnetMask);
            query.bindValue(":dns", dns);
            query.bindValue(":gateway", gateway);

            if (query.exec()) {
                // qDebug() << "insert data successed now!";
                result = true;
            } else {
                qDebug() << "insert data failed again!";
                result = false;
            }
        } else {
            qDebug() << "delete data failed!";
            result = false;
        }
    }

    closeSettingDB();  // 关闭数据库
    system("sync &");
    return result;
}

/**
 * @brief 插入测温信息数据
 */
bool SettingSqlite::insertDBDataForTemMesure(const bool temswitch, const int xpos, const int xlength, const int ypos, const int ylength,const bool abnormityswitch,const float maxtemperature,const float mintemperature,const int temperaturevoice)
{
    createDBTableForTemMesure();
    openSettingDB();  // 启动数据库
    bool result = false;

    QSqlQuery query(*settingDatabase);

    // 插入数据
    QString insertDataSql = QString("insert into %1 (%2, %3, %4, %5, %6, %7, %8, %9, %10, %11) values(:id, :switch, :xpos, :xlength, :ypos, :ylength, :abnormity, :maxtemp, :mintemp, :tempvoice)")
                                    .arg(QString(TEMMESURETABLESTR), QString(IDSTR),
                                    QString(TEMMESURESWITCH),
                                    QString(TEMMESUREXPOS), QString(TEMMESUREXLENGTH),
                                    QString(TEMMESUREYPOS), QString(TEMMESUREYLENGTH), QString(ABNORMITYTABLESTR))
                                    .arg( QString(MAXTEMPERATURESTR), QString(MINTEMPERATURESTR), QString(VOICESTR));
    query.prepare(insertDataSql);
    query.bindValue(":id", QString(DATASTR));
    query.bindValue(":switch", temswitch);
    query.bindValue(":xpos", xpos);
    query.bindValue(":xlength", xlength);
    query.bindValue(":ypos", ypos);
    query.bindValue(":ylength", ylength);
    query.bindValue(":abnormity", abnormityswitch);
    query.bindValue(":maxtemp", maxtemperature);
    query.bindValue(":mintemp", mintemperature);
    query.bindValue(":tempvoice", temperaturevoice);

    if (query.exec()) {
        result =  true;
    } else {
        qDebug() << "insert data failed!";
        // 插入数据失败，先删除当前数据，然后再插入数据
        QString deleteDataSql = QString("delete from %1 where %2 = '%3'")
                                        .arg(QString(TEMMESURETABLESTR), QString(IDSTR), QString(DATASTR));
        if (query.exec(deleteDataSql)) {
            query.prepare(insertDataSql);
            query.bindValue(":id", QString(DATASTR));
            query.bindValue(":switch", temswitch);
            query.bindValue(":xpos", xpos);
            query.bindValue(":xlength", xlength);
            query.bindValue(":ypos", ypos);
            query.bindValue(":ylength", ylength);
            query.bindValue(":abnormity", abnormityswitch);
            query.bindValue(":maxtemp", maxtemperature);
            query.bindValue(":mintemp", mintemperature);
            query.bindValue(":tempvoice", temperaturevoice);

            if (query.exec()) {
                // qDebug() << "insert data successed now!";
                result = true;
            } else {
                qDebug() << "insert data failed again!";
                result = false;
            }
        } else {
            qDebug() << "delete data failed!";
            result = false;
        }
    }

    closeSettingDB();  // 关闭数据库
    system("sync &");
    return result;
}

//add by zhonglx start on 22th June
bool SettingSqlite::insertDBDataForTemMesureParam(const QString obj, const int val)
{
    createDBTableForTemMesure();
    openSettingDB();  // 启动数据库
    bool result = false;

    QSqlQuery query(*settingDatabase);

    // 插入数据
        query.exec(QString("update %1 set %2 = '%3' where %4 = '%5'")
            .arg(TEMMESURETABLESTR).arg(obj).arg(val).arg(IDSTR).arg(DATASTR));

    closeSettingDB();  // 关闭数据库
    system("sync &");
    return result;

}
//add by zhonglx end on 22th June

//add by lijz start on 2022-06-02
bool SettingSqlite::insertDBDataForPassingCondition(const bool healthcode, const bool passHS, const bool passKY, const int passHStime, const int passKYtime)
{
    createDBTableForPassingCondition();
    openSettingDB();  // 启动数据库
    bool result = false;

    QSqlQuery query(*settingDatabase);

    // 插入数据
    QString insertDataSql = QString("insert into %1 (%2, %3, %4, %5, %6, %7) values(:id, :healthcode, :passHS, :passKY, :passHStime, :passKYtime)")
                                    .arg(QString(PASSTABLESTR), QString(IDSTR),
                                    QString(PASSHEALTHCODE),
                                    QString(PASSHS), QString(PASSKY),
                                    QString(PASSHSTIME), QString(PASSKYTIME));
    query.prepare(insertDataSql);
    query.bindValue(":id", QString(DATASTR));
    query.bindValue(":healthcode", healthcode);
    query.bindValue(":passHS", passHS);
    query.bindValue(":passKY", passKY);
    query.bindValue(":passHStime", passHStime);
    query.bindValue(":passKYtime", passKYtime);

    if (query.exec()) {
        result =  true;
    } else {
        qDebug() << "insert data failed!";
        // 插入数据失败，先删除当前数据，然后再插入数据
        QString deleteDataSql = QString("delete from %1 where %2 = '%3'")
                                        .arg(QString(PASSTABLESTR), QString(IDSTR), QString(DATASTR));
        if (query.exec(deleteDataSql)) {
            query.prepare(insertDataSql);

            query.bindValue(":id", QString(DATASTR));
            query.bindValue(":healthcode", healthcode);
            query.bindValue(":passHS", passHS);
            query.bindValue(":passKY", passKY);
            query.bindValue(":passHStime", passHStime);
            query.bindValue(":passKYtime", passKYtime);

            if (query.exec()) {
                // qDebug() << "insert data successed now!";
                result = true;
            } else {
                qDebug() << "insert data failed again!";
                result = false;
            }
        } else {
            qDebug() << "delete data failed!";
            result = false;
        }
    }

    closeSettingDB();  // 关闭数据库
    return result;

}

/*
 * 插入nfc和开门方式参数
*/
bool SettingSqlite::insertDBDataForNFCandOpenDoorParam(const int OpenDootTime, const int RebootTime, const int OpenDoorWay)
{
    createDBTableForOpenDoorParams();
    openSettingDB();  // 启动数据库
    bool result = false;

    QSqlQuery query(*settingDatabase);

    // 插入数据
    QString insertDataSql = QString("insert into %1 (%2, %3, %4, %5) values(:id, :opendoortime, :reboottime, :opendoorway)")
                                    .arg(QString(OPENDOORSETPARAMSTABLESTR), QString(IDSTR),
                                    QString(OPENDOORTIMESTR), QString(REBOOTTIMESTR), QString(OPENDOORWAYSTR));
    query.prepare(insertDataSql);
    query.bindValue(":id", QString(DATASTR));
    query.bindValue(":opendoortime", OpenDootTime);
    query.bindValue(":reboottime", RebootTime);
    query.bindValue(":opendoorway", OpenDoorWay);

    if (query.exec()) {
        result =  true;
    } else {
        qDebug() << "insert data failed!";
        // 插入数据失败，先删除当前数据，然后再插入数据
        QString deleteDataSql = QString("delete from %1 where %2 = '%3'")
                                        .arg(QString(OPENDOORSETPARAMSTABLESTR), QString(IDSTR), QString(DATASTR));
        if (query.exec(deleteDataSql)) {
            query.prepare(insertDataSql);
            query.bindValue(":id", QString(DATASTR));
            query.bindValue(":opendoortime", OpenDootTime);
            query.bindValue(":reboottime", RebootTime);
            query.bindValue(":opendoorway", OpenDoorWay);

            if (query.exec()) {
                // qDebug() << "insert data successed now!";
                result = true;
            } else {
                qDebug() << "insert data failed again!";
                result = false;
            }
        } else {
            qDebug() << "delete data failed!";
            result = false;
        }
    }

    closeSettingDB();  // 关闭数据库
    system("sync &");
    return result;
}

/**
 * @brief 获取屏幕亮度的值
 * 
 * @param int type  # 1 表示屏幕亮度 2 表示补光灯亮度 3 表示音量 #
 */
int SettingSqlite::getDBDataForSystemSetting(int type)
{
    openSettingDB();  // 启动数据库

    QSqlQuery query(*settingDatabase);
    query.exec(QString("select * from %1")
                       .arg(QString(SETTINGTABLESTR)));  // 查询表 settingTable

    int res;
    if (type == 1) {
        res = 78;
    } else if (type == 2) {
        res = 80;
    } else if (type == 3) {
        res = 50;
    } else {
        closeSettingDB();  // 关闭数据库
        return -1;
    }

    if (type == 1 || type == 2 || type == 3) {
        if (query.isSelect()) {
            while (query.next()) {
                if (query.value(0).toString() == QString(DATASTR)) {
                    res = query.value(type).toInt();
                }
            }
        }
    }

    closeSettingDB();  // 关闭数据库

    return res;
}

bool SettingSqlite::getDBDataForVoiceSwitch()
{
    openSettingDB();  // 启动数据库

    QSqlQuery query(*settingDatabase);
    query.exec(QString("select * from %1")
                       .arg(QString(SETTINGTABLESTR)));  // 查询表 settingTable

    bool res = true;

    if (query.isSelect()) {
        while (query.next()) {
            if (query.value(0).toString() == QString(DATASTR)) {
                res = query.value(4).toBool();
            }
        }
    }

    closeSettingDB();  // 关闭数据库

    return res;
}

bool SettingSqlite::getDBDataForPassDirection()
{
    openSettingDB();  // 启动数据库

    QSqlQuery query(*settingDatabase);
    query.exec(QString("select * from %1")
                       .arg(QString(FACEPARAMSTABLESTR)));  // 查询表 PLATFORMSETTINGTABLESTR

    bool res = false;

    if (query.isSelect()) {
        while (query.next()) {
            if (query.value(0).toString() == QString(DATASTR)) {
                res = query.value(4).toBool();
            }
        }
    }

    closeSettingDB();  // 关闭数据库

    return res;
}

int SettingSqlite::getDBDataForFaceRatio()
{
    openSettingDB();  // 启动数据库

    QSqlQuery query(*settingDatabase);
    query.exec(QString("select * from %1")
                       .arg(QString(FACEPARAMSTABLESTR)));  // 查询表 FACEPARAMSTABLESTR

    int res = 18;

    if (query.isSelect()) {
        while (query.next()) {
            if (query.value(0).toString() == QString(DATASTR)) {
                res = query.value(1).toInt();
            }
        }
    }

    closeSettingDB();  // 关闭数据库

    return res;
}

int SettingSqlite::getDBDataForFaceThreshold()
{
    openSettingDB();  // 启动数据库

    QSqlQuery query(*settingDatabase);
    query.exec(QString("select * from %1")
                       .arg(QString(FACEPARAMSTABLESTR)));  // 查询表 FACEPARAMSTABLESTR

    int res = 80;

    if (query.isSelect()) {
        while (query.next()) {
            if (query.value(0).toString() == QString(DATASTR)) {
                res = query.value(2).toInt();
            }
        }
    }

    closeSettingDB();  // 关闭数据库

    return res;
}

bool SettingSqlite::getDBDataForLivingDetect()
{
    openSettingDB();  // 启动数据库

    QSqlQuery query(*settingDatabase);
    query.exec(QString("select * from %1")
                       .arg(QString(FACEPARAMSTABLESTR)));  // 查询表 FACEPARAMSTABLESTR

    bool res = true;

    if (query.isSelect()) {
        while (query.next()) {
            if (query.value(0).toString() == QString(DATASTR)) {
                res = query.value(3).toBool();
            }
        }
    }

    closeSettingDB();  // 关闭数据库

    return res;
}

bool SettingSqlite::getDBDataForFourGSwitch()
{
    openSettingDB();  // 启动数据库

    QSqlQuery query(*settingDatabase);
    query.exec(QString("select * from %1")
                       .arg(QString(NETWORKSETTINGTABLESTR)));  // 查询表 NETWORKSETTINGTABLESTR

    bool res = true;

    if (query.isSelect()) {
        while (query.next()) {
            if (query.value(0).toString() == QString(DATASTR)) {
                res = query.value(1).toBool();
            }
        }
    }

    closeSettingDB();  // 关闭数据库

    return res;
}

bool SettingSqlite::getDBDataForWifiSwitch()
{
    openSettingDB();  // 启动数据库

    QSqlQuery query(*settingDatabase);
    query.exec(QString("select * from %1")
                       .arg(QString(NETWORKSETTINGTABLESTR)));  // 查询表 NETWORKSETTINGTABLESTR

    bool res = true;

    if (query.isSelect()) {
        while (query.next()) {
            if (query.value(0).toString() == QString(DATASTR)) {
                res = query.value(2).toBool();
            }
        }
    }

    closeSettingDB();  // 关闭数据库

    return res;
}

bool SettingSqlite::getDBDataForEthernetSwitch()
{
    openSettingDB();  // 启动数据库

    QSqlQuery query(*settingDatabase);
    query.exec(QString("select * from %1")
                       .arg(QString(NETWORKSETTINGTABLESTR)));  // 查询表 NETWORKSETTINGTABLESTR

    bool res = true;

    if (query.isSelect()) {
        while (query.next()) {
            if (query.value(0).toString() == QString(DATASTR)) {
                res = query.value(3).toBool();
            }
        }
    }

    closeSettingDB();  // 关闭数据库

    return res;
}

QString SettingSqlite::getDBDataForWifiName()
{
    openSettingDB();  // 启动数据库

    QSqlQuery query(*settingDatabase);
    query.exec(QString("select * from %1")
                       .arg(QString(WIFITABLESTR)));  // 查询表 WIFITABLESTR

    QString res = "";

    if (query.isSelect()) {
        while (query.next()) {
            if (query.value(0).toString() == QString(DATASTR)) {
                res = query.value(1).toString();
            }
        }
    }

    closeSettingDB();  // 关闭数据库

    return res;
}

QString SettingSqlite::getDBDataForWifiPassword()
{
    openSettingDB();  // 启动数据库

    QSqlQuery query(*settingDatabase);
    query.exec(QString("select * from %1")
                       .arg(QString(WIFITABLESTR)));  // 查询表 WIFITABLESTR

    QString res = "";

    if (query.isSelect()) {
        while (query.next()) {
            if (query.value(0).toString() == QString(DATASTR)) {
                res = query.value(2).toString();
            }
        }
    }

    closeSettingDB();  // 关闭数据库

    return res;
}

QString SettingSqlite::getDBDataForIpAddress()
{
    openSettingDB();  // 启动数据库

    QSqlQuery query(*settingDatabase);
    query.exec(QString("select * from %1")
                       .arg(QString(ETHERNETTABLESTR)));  // 查询表 ETHERNETTABLESTR

    QString res = "";

    if (query.isSelect()) {
        while (query.next()) {
            if (query.value(0).toString() == QString(DATASTR)) {
                res = query.value(1).toString();
            }
        }
    }

    closeSettingDB();  // 关闭数据库

    return res;
}

QString SettingSqlite::getDBDataForSubnetMask()
{
    openSettingDB();  // 启动数据库

    QSqlQuery query(*settingDatabase);
    query.exec(QString("select * from %1")
                       .arg(QString(ETHERNETTABLESTR)));  // 查询表 ETHERNETTABLESTR

    QString res = "";

    if (query.isSelect()) {
        while (query.next()) {
            if (query.value(0).toString() == QString(DATASTR)) {
                res = query.value(2).toString();
            }
        }
    }

    closeSettingDB();  // 关闭数据库

    return res;
}

QString SettingSqlite::getDBDataForDns()
{
    openSettingDB();  // 启动数据库

    QSqlQuery query(*settingDatabase);
    query.exec(QString("select * from %1")
                       .arg(QString(ETHERNETTABLESTR)));  // 查询表 ETHERNETTABLESTR

    QString res = "";

    if (query.isSelect()) {
        while (query.next()) {
            if (query.value(0).toString() == QString(DATASTR)) {
                res = query.value(3).toString();
            }
        }
    }

    closeSettingDB();  // 关闭数据库

    return res;
}

QString SettingSqlite::getDBDataForGateway()
{
    openSettingDB();  // 启动数据库

    QSqlQuery query(*settingDatabase);
    query.exec(QString("select * from %1")
                       .arg(QString(ETHERNETTABLESTR)));  // 查询表 ETHERNETTABLESTR

    QString res = "";

    if (query.isSelect()) {
        while (query.next()) {
            if (query.value(0).toString() == QString(DATASTR)) {
                res = query.value(4).toString();
            }
        }
    }

    closeSettingDB();  // 关闭数据库

    return res;
}

QString SettingSqlite::getDBDataForPlatformAddress()
{
    openSettingDB();  // 启动数据库

    QSqlQuery query(*settingDatabase);
    query.exec(QString("select * from %1")
                       .arg(QString(PLATFORMSETTINGTABLESTR)));  // 查询表 WIFITABLESTR


    QString res = "https://workapp.komect.com";


    if (query.isSelect()) {
        while (query.next()) {
            if (query.value(0).toString() == QString(DATASTR)) {
                res = query.value(1).toString();
            }
        }
    }

    closeSettingDB();  // 关闭数据库

    return res;
}

bool SettingSqlite::getDBDataForTemMesureSwitch()
{
    openSettingDB();  // 启动数据库

    QSqlQuery query(*settingDatabase);
    query.exec(QString("select * from %1")
                       .arg(QString(TEMMESURETABLESTR)));  // 查询表 WIFITABLESTR

    bool res = false;

    if (query.isSelect()) {
        while (query.next()) {
            if (query.value(0).toString() == QString(DATASTR)) {
                res = query.value(1).toBool();
            }
        }
    }

    closeSettingDB();  // 关闭数据库

    return res;
}

bool SettingSqlite::getDBDataForabnormitySwitch()
{
    openSettingDB();  // 启动数据库

    QSqlQuery query(*settingDatabase);
    query.exec(QString("select * from %1")
                       .arg(QString(TEMMESURETABLESTR)));  // 查询表 WIFITABLESTR

    bool res = false;

    if (query.isSelect()) {
        while (query.next()) {
            if (query.value(0).toString() == QString(DATASTR)) {
                res = query.value(6).toBool();
            }
        }
    }

    closeSettingDB();  // 关闭数据库

    return res;
}

int SettingSqlite::getDBDataForTemMesureXpos()
{
    openSettingDB();  // 启动数据库

    QSqlQuery query(*settingDatabase);
    query.exec(QString("select * from %1")
                       .arg(QString(TEMMESURETABLESTR)));  // 查询表 WIFITABLESTR

    int res = -1;

    if (query.isSelect()) {
        while (query.next()) {
            if (query.value(0).toString() == QString(DATASTR)) {
                res = query.value(2).toInt();
            }
        }
    }

    closeSettingDB();  // 关闭数据库

    return res;
}

int SettingSqlite::getDBDataForTemMesureXlength()
{
    openSettingDB();  // 启动数据库

    QSqlQuery query(*settingDatabase);
    query.exec(QString("select * from %1")
                       .arg(QString(TEMMESURETABLESTR)));  // 查询表 WIFITABLESTR

    int res = -1;

    if (query.isSelect()) {
        while (query.next()) {
            if (query.value(0).toString() == QString(DATASTR)) {
                res = query.value(3).toInt();
            }
        }
    }

    closeSettingDB();  // 关闭数据库

    return res;
}

int SettingSqlite::getDBDataForTemMesureYpos()
{
    openSettingDB();  // 启动数据库

    QSqlQuery query(*settingDatabase);
    query.exec(QString("select * from %1")
                       .arg(QString(TEMMESURETABLESTR)));  // 查询表 WIFITABLESTR

    int res = -1;

    if (query.isSelect()) {
        while (query.next()) {
            if (query.value(0).toString() == QString(DATASTR)) {
                res = query.value(4).toInt();
            }
        }
    }

    closeSettingDB();  // 关闭数据库

    return res;
}

int SettingSqlite::getDBDataForTemMesureYlength()
{
    openSettingDB();  // 启动数据库

    QSqlQuery query(*settingDatabase);
    query.exec(QString("select * from %1")
                       .arg(QString(TEMMESURETABLESTR)));  // 查询表 WIFITABLESTR

    int res = -1;

    if (query.isSelect()) {
        while (query.next()) {
            if (query.value(0).toString() == QString(DATASTR)) {
                res = query.value(5).toInt();
            }
        }
    }

    closeSettingDB();  // 关闭数据库

    return res;
}
//add by zhonglx start on 22th June
float SettingSqlite::getDBDataForMaxTemperature()
{
    openSettingDB();  // 启动数据库

    QSqlQuery query(*settingDatabase);
    query.exec(QString("select * from %1")
                       .arg(QString(TEMMESURETABLESTR)));  // 查询表 WIFITABLESTR

    float res = 37.3;

    if (query.isSelect()) {
        while (query.next()) {
            if (query.value(0).toString() == QString(DATASTR)) {
                res = query.value(7).toFloat();
            }
        }
    }

    closeSettingDB();  // 关闭数据库

    return res;
}

float SettingSqlite::getDBDataForMinTemperature()
{
    openSettingDB();  // 启动数据库

    QSqlQuery query(*settingDatabase);
    query.exec(QString("select * from %1")
                       .arg(QString(TEMMESURETABLESTR)));  // 查询表 WIFITABLESTR

    float res = 35.0;

    if (query.isSelect()) {
        while (query.next()) {
            if (query.value(0).toString() == QString(DATASTR)) {
                res = query.value(8).toFloat();
            }
        }
    }

    closeSettingDB();  // 关闭数据库

    return res;
}

int SettingSqlite::getDBDataForTemVoice()
{
    openSettingDB();  // 启动数据库

    QSqlQuery query(*settingDatabase);
    query.exec(QString("select * from %1")
                       .arg(QString(TEMMESURETABLESTR)));  // 查询表 WIFITABLESTR

    int res = 100;

    if (query.isSelect()) {
        while (query.next()) {
            if (query.value(0).toString() == QString(DATASTR)) {
                res = query.value(9).toInt();
            }
        }
    }

    closeSettingDB();  // 关闭数据库
    qDebug()<<"getDBDataForTemVoice  res=="<<res;

    return res;
}
//add by zhonglx end on 22th June

int SettingSqlite::getDBDataForOpenDoorTime()
{
    openSettingDB();  // 启动数据库

    QSqlQuery query(*settingDatabase);
    query.exec(QString("select * from %1")
                       .arg(QString(OPENDOORSETPARAMSTABLESTR)));  // 查询表 FACEPARAMSTABLESTR

    int res = 121;

    if (query.isSelect()) {
        while (query.next()) {
            if (query.value(0).toString() == QString(DATASTR)) {
                res = query.value(1).toInt();
            }
        }
    }

    closeSettingDB();  // 关闭数据库

    return res;
}

int SettingSqlite::getDBDataForRebootTime()
{
    openSettingDB();  // 启动数据库

    QSqlQuery query(*settingDatabase);
    query.exec(QString("select * from %1")
                       .arg(QString(OPENDOORSETPARAMSTABLESTR)));  // 查询表 FACEPARAMSTABLESTR

    int res = 2;

    if (query.isSelect()) {
        while (query.next()) {
            if (query.value(0).toString() == QString(DATASTR)) {
                res = query.value(2).toInt();
            }
        }
    }

    closeSettingDB();  // 关闭数据库

    return res;
}

int SettingSqlite::getDBDataForOpenDoorWay()
{
    openSettingDB();  // 启动数据库

    QSqlQuery query(*settingDatabase);
    query.exec(QString("select * from %1")
                       .arg(QString(OPENDOORSETPARAMSTABLESTR)));  // 查询表 FACEPARAMSTABLESTR

    int res = 18;

    if (query.isSelect()) {
        while (query.next()) {
            if (query.value(0).toString() == QString(DATASTR)) {
                res = query.value(3).toInt();
            }
        }
    }

    closeSettingDB();  // 关闭数据库

    return res;
}

//获取通行条件 是否判断健康码 核酸 抗原
bool SettingSqlite::getDBDataForPassingCondition(int type)
{
    openSettingDB();  // 启动数据库

    QSqlQuery query(*settingDatabase);
    query.exec(QString("select * from %1")
                       .arg(QString(PASSTABLESTR)));  // 查询表

    bool res = false;

    if (type == 1 || type == 2 || type == 3) {
        if (query.isSelect()) {
            while (query.next()) {
                if (query.value(0).toString() == QString(DATASTR)) {
                    res = query.value(type).toBool();
                }
            }
        }
    }

    closeSettingDB();  // 关闭数据库

    return res;
}

int SettingSqlite::getDBDataForPassingConditiontime(int type)
{
    openSettingDB();  // 启动数据库

    QSqlQuery query(*settingDatabase);
    query.exec(QString("select * from %1")
                       .arg(QString(PASSTABLESTR)));  // 查询表

    int res = -1;


    if (type == 1 || type == 2) {
        if (query.isSelect()) {
            while (query.next()) {
                if (query.value(0).toString() == QString(DATASTR)) {
                    res = query.value(type + 3).toInt();
                }
            }
        }
    }

    closeSettingDB();  // 关闭数据库

    return res;
}

/**
 * @brief 创建保存平台人脸下发、和家固话平台设置的数据表
 */
void SettingSqlite::createDBTableForFordownloadfaceAndPlatformVoip()
{
    openSettingDB();  // 启动数据库

    QSqlQuery query(*settingDatabase);

    // 判断 数据表(table) 是否已经存在
    query.exec(QString("select count(*) from sqlite_master where type='table' and name='%1'")
                       .arg(QString(PLATFORMDOWNLAORFACEANDVOIPTABLESTR)));
    if (query.next()) {
        if (query.value(0).toInt() == 0) {  // 表不存在
            qDebug() << "setting table " << QString(PLATFORMDOWNLAORFACEANDVOIPTABLESTR) << "doesn't exist!";
        } else {  // 表存在
            // qDebug() << "setting table " << QString(PLATFORMDOWNLAORFACEANDVOIPTABLESTR) << "exists!";

            closeSettingDB();  // 关闭数据库
            return;
        }
    }

    // 创建数据库表 platformSettingTable
    QString createTableSql = QString("create table %1(%2 varchar primary key, %3 int, %4 int)")
            .arg(QString(PLATFORMDOWNLAORFACEANDVOIPTABLESTR), QString(IDSTR),
                 QString(DOWNLAORFACESTR), QString(PLATFORMVOIPSTR));
    if (!query.exec(createTableSql)) {
        qDebug() << "create setting table failed!";
    } else {
        qDebug() << "setting table created successfully!";
    }

    closeSettingDB();   // 关闭数据库
}


/**
 * @brief 插入平台设置数据
 */
bool SettingSqlite::insertDBDataForFordownloadfaceAndPlatformVoip(const int downloadFace,const int platformVoip)
{
    createDBTableForFordownloadfaceAndPlatformVoip();
    openSettingDB();  // 启动数据库
    bool result = false;

    QSqlQuery query(*settingDatabase);

    // 插入数据
    QString insertDataSql = QString("insert into %1 (%2, %3, %4) values(:id, :DownloadFace, :PlatformVoip)")
            .arg(QString(PLATFORMDOWNLAORFACEANDVOIPTABLESTR), QString(IDSTR),
                 QString(DOWNLAORFACESTR),QString(PLATFORMVOIPSTR));
    query.prepare(insertDataSql);
    query.bindValue(":id", QString(DATASTR));
    query.bindValue(":DownloadFace", downloadFace);
    query.bindValue(":PlatformVoip", platformVoip);

    if (query.exec()) {
        result =  true;
    } else {
        qDebug() << "insert data failed!";
        // 插入数据失败，先删除当前数据，然后再插入数据
        QString deleteDataSql = QString("delete from %1 where %2 = '%3'")
                .arg(QString(PLATFORMDOWNLAORFACEANDVOIPTABLESTR), QString(IDSTR), QString(DATASTR));
        if (query.exec(deleteDataSql)) {
            query.prepare(insertDataSql);
            query.bindValue(":id", QString(DATASTR));
            query.bindValue(":DownloadFace", downloadFace);
            query.bindValue(":PlatformVoip", platformVoip);

            if (query.exec()) {
                // qDebug() << "insert data successed now!";
                result = true;
            } else {
                qDebug() << "insert data failed again!";
                result = false;
            }
        } else {
            qDebug() << "delete data failed!";
            result = false;
        }
    }

    closeSettingDB();  // 关闭数据库
    system("sync &");
    return result;
}

int SettingSqlite::getDBDataFordownloadface()
{
    openSettingDB();  // 启动数据库

    QSqlQuery query(*settingDatabase);
    query.exec(QString("select * from %1")
                       .arg(QString(PLATFORMDOWNLAORFACEANDVOIPTABLESTR)));  // 查询表 WIFITABLESTR

    int res = 0;

    if (query.isSelect()) {
        while (query.next()) {
            if (query.value(0).toString() == QString(DATASTR)) {
                res = query.value(1).toInt();
            }
        }
    }

    closeSettingDB();  // 关闭数据库

    return res;
}

int SettingSqlite::getDBDataForPlatformVoip()
{
    openSettingDB();  // 启动数据库

    QSqlQuery query(*settingDatabase);
    query.exec(QString("select * from %1")
                       .arg(QString(PLATFORMDOWNLAORFACEANDVOIPTABLESTR)));  // 查询表 WIFITABLESTR

    int res = 0;

    if (query.isSelect()) {
        while (query.next()) {
            if (query.value(0).toString() == QString(DATASTR)) {
                res = query.value(2).toInt();
            }
        }
    }

    closeSettingDB();  // 关闭数据库

    return res;
}

bool SettingSqlite::queryAddIDWithsql(QString tableName, QString sql)
{
    openSettingDB();  // 启动数据库
    qDebug() << "queryAddIDWithsql()";
    QSqlQuery query(*settingDatabase);

    query.exec(QString("select * from sqlite_master where name = '%1' and sql like '%%2%'").arg(tableName, sql));
    while (query.next()) {
        closeSettingDB();  // 关闭数据库
        return true;
    }
    query.exec(QString("alter table %1 add column %2 INTEGER default 0").arg(tableName, sql));
    closeSettingDB();  // 关闭数据库
    return true;
}

QString SettingSqlite::getDBmanualaddrDataForPlatformAddress()
{
    openSettingDB();  // 启动数据库

    QSqlQuery query(*settingDatabase);
    query.exec(QString("select * from %1")
                       .arg(QString(PLATFORMSETTINGTABLESTR)));  // 查询表 WIFITABLESTR

    QString res = "https://workapp.komect.com";


    if (query.isSelect()) {
        while (query.next()) {
            if (query.value(0).toString() == QString(DATASTR)) {
                res = query.value(2).toString();
            }
        }
    }

    closeSettingDB();  // 关闭数据库

    return res;
}

QString SettingSqlite::getDBDataForPlatformzjjAddress()
{
    openSettingDB();  // 启动数据库

    QSqlQuery query(*settingDatabase);
    query.exec(QString("select * from %1")
                       .arg(QString(ZJJPLATFORMSETTINGTABLESTR)));  // 查询表 WIFITABLESTR

    QString res = "http://47.115.18.4:1820";

    if (query.isSelect()) {
        while (query.next()) {
            if (query.value(0).toString() == QString(DATASTR)) {
                res = query.value(1).toString();
            }
        }
    }

    closeSettingDB();  // 关闭数据库

    return res;
}

/**
 * @brief 插入平台设置数据
 */
bool SettingSqlite::insertDBDataForzjjPlatformSetting(const QString platformAddress)
{
    createDBTableForzjjPlatformSetting();
    openSettingDB();  // 启动数据库
    bool result = false;

    QSqlQuery query(*settingDatabase);

    // 插入数据
    QString insertDataSql = QString("insert into %1 (%2, %3) values(:id, :platformAddress)")
                                    .arg(QString(ZJJPLATFORMSETTINGTABLESTR), QString(IDSTR),
                                    QString(PLATFORMADDRESSSTR));
    query.prepare(insertDataSql);
    query.bindValue(":id", QString(DATASTR));
    query.bindValue(":platformAddress", platformAddress);



    if (query.exec()) {
        result =  true;
    } else {
        qDebug() << "insert data failed!";
        // 插入数据失败，先删除当前数据，然后再插入数据
        QString deleteDataSql = QString("delete from %1 where %2 = '%3'")
                                        .arg(QString(ZJJPLATFORMSETTINGTABLESTR), QString(IDSTR), QString(DATASTR));
        if (query.exec(deleteDataSql)) {
            query.prepare(insertDataSql);
            query.bindValue(":id", QString(DATASTR));
            query.bindValue(":platformAddress", platformAddress);

            if (query.exec()) {
                // qDebug() << "insert data successed now!";
                result = true;
            } else {
                qDebug() << "insert data failed again!";
                result = false;
            }
        } else {
            qDebug() << "delete data failed!";
            result = false;
        }
    }

    closeSettingDB();  // 关闭数据库
    system("sync &");
    return result;
}

/**
 * @brief 创建保存平台设置的数据表
 */
void SettingSqlite::createDBTableForzjjPlatformSetting()
{
    openSettingDB();  // 启动数据库

    QSqlQuery query(*settingDatabase);

    // 判断 数据表(table) 是否已经存在
    query.exec(QString("select count(*) from sqlite_master where type='table' and name='%1'")
               .arg(QString(ZJJPLATFORMSETTINGTABLESTR)));
    if (query.next()) {
        if (query.value(0).toInt() == 0) {  // 表不存在
            qDebug() << "setting table " << QString(ZJJPLATFORMSETTINGTABLESTR) << "doesn't exist!";
        } else {  // 表存在
            // qDebug() << "setting table " << QString(ZJJPLATFORMSETTINGTABLESTR) << "exists!";

            closeSettingDB();  // 关闭数据库
            return;
        }
    }

    // 创建数据库表 platformSettingTable
    QString createTableSql = QString("create table %1(%2 varchar primary key, %3 varchar)")
                                     .arg(QString(ZJJPLATFORMSETTINGTABLESTR), QString(IDSTR),
                                     QString(PLATFORMADDRESSSTR));
    if (!query.exec(createTableSql)) {
        qDebug() << "create setting table failed!";
    } else {
        qDebug() << "setting table created successfully!";
    }

    closeSettingDB();   // 关闭数据库
}
