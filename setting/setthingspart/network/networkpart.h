#ifndef NETWORKPART_H
#define NETWORKPART_H

#include <QObject>
#include <QSerialPort>
#include <QTimer>
#include <QMutex>
#include <QEventLoop>
#include <QProcess>


class Networkpart : public QObject
{
    Q_OBJECT

public:
    
    static Networkpart& getInstance();
    QString getCurrentConnectedWifi();                  //获取WiFi名字
    QString getCurInterface();                          //获取当前系统正在使用的网卡, 同时检查优先级并重置
    QString hasSavedThisSsid(QString ssid);             //检查是否保存过这个密码
    bool get4GDNS(QString &dns1_4g, QString &dns2_4g);  //获取4G DNS
    void addDefaultDns();                               //每次开4G约10s后，都应该调用此函数，把默认dns加回去
    void startConnman();
    char *netserverget(char *type);                     //获取网络服务信息
    void restartnetserver();                            //重启netserver服务
    void resetDefaultInterface(QString interface_tobe_set); //重置网络优先级
    void addDefaultGateway(QString interface);          //根据网卡添加默认网关
    QString wifiNameCheck(QString &g_wifiname_connected);                   //检查WiFi名是否是中文
    static QString getCmdResult(const std::string &strCmd);     //执行cmd命令，并获取命令输出

public slots:
    


protected:

protected slots:
    //WIFI相关
    void SlotConnmanctl();

signals:

private:
    explicit Networkpart();
    ~Networkpart();
    static Networkpart _instance;
    
    QProcess *conn_process;

    QTimer *addDefaultDnsTimer;
    QTimer *fourG_switch_timer;
    bool isUserLink;
    int linkCount;
    bool is_wifi_on;
    bool is_wifi_connected;
    bool is_wifi_using;
    bool is_4g_using;
    bool is_eth_connected;
    bool is_4g_restarting;

    bool is_4g_on;

    bool is_ethernet_on;
    bool wifi_connecting;

    char againwifi;
    
    QStringList g_wifilist;
    QStringList connmanctl_args;
    QString wifi_key;
    QString g_wifiname;
    QString g_password;
};

#endif
