#ifndef NETWORK_H
#define NETWORK_H

#include <QWidget>
#include "ui_network.h"
#include "networkinfo.h"
#include "qtkeyboard.h"
#include "pingtest.h"


#include <QProcess>
#include <QMouseEvent>
#include <QTimer>
#include <QListWidgetItem>
#include <QSerialPort>
#include "setthingspart/network/networkpart.h"
#include "setthingspart/network/pingthread.h"
#include "setthingspart/systemset/setthingspart.h"

class Network : public QWidget
{
    Q_OBJECT
    void initNetworkStatus();
    void updateWifiList();
    void updateLinkStatus();
    QString getCurrentConnectedWifi();
    bool isNetworkChanged();
    bool initFromDB();
    void addDefaultDns();
    void addDefaultGateway(QString interface);
    void checkNetwork(QString interface, int count);
    QString getCurUsedInterface();
    void wifiStatusMonitor();
    void checkNetserver(QString &netservice_result);
    void startConnman();
	void fourGMonitor(void);	//4G复位监控

public:
    explicit Network(QWidget *parent = nullptr);
    ~Network();

    void set4gPower(bool status);
    void setWifiPower(bool status);
    void setEthernetPower(bool status);
    QString hasSavedThisSsid(QString ssid);
	static QString getCmdResult(const std::string &strCmd);
    void closeEthernet();           //供外部初始化完后，根据数据库信息来选择是否要关闭以太网

protected:
    void showEvent(QShowEvent *);
    void hideEvent(QHideEvent *);

protected slots:
    //开关、返回按钮
    void SlotClickBack();
    void SlotClick4G(bool);
    void SlotClickWIFI(bool);
    void SlotClickEthernet(bool);

    //WIFI相关
    void SlotClickScan();
    void SlotSelectWifi(QListWidgetItem *wifiname);
    void SlotClickLink();
    void SlotClickCancel();

    //ping测试相关
	void SlotClickPing();
    void SlotPingBack();

    void SlotPingFinished(QString interface, QString result);

    //定时检查网络状态
    void checkNetStatus_timeout();

    //网络属性设置
    void SlotSaveNetworkInfoWifi();
    void SlotClickNetInfoBackWifi();
    void SlotSaveNetworkInfoEthernet();
    void SlotClickNetInfoBackEthernet();

    void SlotaddDefaultDnsTimer();
    //监控
    void SlotNetserverTimeout();
    //用户手动切换网络等30s
    void SlotNetworkChangeFinished();
	//用户手动切换4G等3s,防止频繁点击导致4G模块被莫名占用
    void SlotFourGChangeFinished();

signals:
    void signal_back_network();

private:
    Ui::Network *ui;
    S_QKeyBoard *keyboard;
    // NetworkInfo *netinfo_wifi;
    NetworkInfo *netinfo_ethernet;
    PingTest *pingtest;
    QTimer *addDefaultDnsTimer;
    QTimer *network_change_timer;


    QProcess *conn_process;
    QTimer *timer;
    QTimer *netserver_monitor;
	QTimer *fourG_switch_timer;
    QStringList g_wifilist;
    QStringList connmanctl_args;
    QString wifi_key;
    QString g_wifiname;
    QString g_password;
    QString g_wifiname_connected;
    QString g_password_connected;
    QString preUsedInterface;   //已废弃
    QString preInterface;
    QString dns1_4g, dns2_4g;
    PingThread pingthread;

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

};

#endif
