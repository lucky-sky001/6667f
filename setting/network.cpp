#include "ui_network.h"
#include "network.h"
#include "pingtest.h"
#include "setthingspart/network/dbserver.h"
#include "netserver.h"
#include "setthingspart/network/pingthread.h"
#include "setting.h"
#include "setthingspart/network/network_clib/ppp.h"

#include <QStringList>
#include <iostream>
#include <string>
#include <cstdlib>
#include "messagebox.h"
#include <QListWidget>
#include <QDockWidget>
#include <QPainter>
#include <QFile>
#include <QDebug>

#define WIFI_FAVORITE  ( 1 )
#define WIFI_AUTOCONNECT   ( 1 )

#define INTERFACE_FOURG     "ppp0"
#define INTERFACE_WLAN      "wlan0"
#define INTERFACE_ETHERNET  "eth0"

#define FOURG_SWITCH_WAIT_MS	( 3000 )

extern "C" { 
    void g_free(void *);
}


Network::Network(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::Network)
{
    ui->setupUi(this);
    setAttribute(Qt::WA_StyledBackground,true);
    ui->btn_4g->setStyleSheet("color:#8f8f8f");
    ui->btn_wifi->setStyleSheet("color:#8f8f8f");
    ui->btn_ethernet->setStyleSheet("color:#8f8f8f");

    this->hide();
    ui->listWidget->hide();
    ui->btn_scan->hide();
    ui->label_scan->hide();
    ui->widget_input_pwd->hide();
    connect(ui->btn_scan, SIGNAL(clicked()), this, SLOT(SlotClickScan()));
    connect(ui->listWidget, SIGNAL(itemClicked(QListWidgetItem *)), this, SLOT(SlotSelectWifi(QListWidgetItem *)));
    connect(ui->btn_link, SIGNAL(clicked()), this, SLOT(SlotClickLink()));
    connect(ui->btn_cancel, SIGNAL(clicked()), this, SLOT(SlotClickCancel()));
    connect(ui->btn_back, SIGNAL(clicked()), this ,SLOT(SlotClickBack()));
    connect(ui->btn_ping, SIGNAL(clicked()), this, SLOT(SlotClickPing()));
    
    //网络开关按钮
    connect(ui->btn_4g, SIGNAL(clicked(bool)), this, SLOT(SlotClick4G(bool)));
    connect(ui->btn_wifi, SIGNAL(clicked(bool)), this, SLOT(SlotClickWIFI(bool)));
    connect(ui->btn_ethernet, SIGNAL(clicked(bool)), this, SLOT(SlotClickEthernet(bool)));

    //网络ping线程
    connect(&pingthread, SIGNAL(SigPingFinished(QString, QString)), this, SLOT(SlotPingFinished(QString, QString)));

    //ping 页面
    pingtest = new PingTest(this);
	connect(pingtest, SIGNAL(signal_back_ping()), this, SLOT(SlotPingBack()));
	pingtest->setGeometry(0, 0, width(), height());

    //netserver监控
    netserver_monitor = new QTimer(this);
    connect(netserver_monitor, SIGNAL(timeout()), this, SLOT(SlotNetserverTimeout()));
    
    //以太网属性设置页面
    netinfo_ethernet = new NetworkInfo(this);
    connect(netinfo_ethernet, SIGNAL(signal_saved()), this, SLOT(SlotSaveNetworkInfoEthernet()));
    connect(netinfo_ethernet, SIGNAL(signal_back()),this,SLOT(SlotClickNetInfoBackEthernet()));
    netinfo_ethernet->setGeometry(0, 0, width(), height());
    
	keyboard = new S_QKeyBoard(this);
    keyboard->setMinimumHeight(400);
    keyboard->hide();
    
    is_ethernet_on = false;
    is_eth_connected = false;
    
    is_4g_on = false;
    is_4g_using = false;
    is_4g_restarting = false;
    
    is_wifi_on = false;
	wifi_connecting = false;
    isUserLink = false;
    linkCount = 0;
    is_wifi_connected = false;
	is_wifi_using = false;
    
    
    preUsedInterface = "";
    preInterface = QString("");
    againwifi = 0;

    //4G打开，恢复dns timer
    addDefaultDnsTimer = new QTimer(this);
    connect(addDefaultDnsTimer, SIGNAL(timeout()), this, SLOT(SlotaddDefaultDnsTimer()));

    //网络切换定时器，监控用户切换网络，定时到时说明用户不再切换网络
    network_change_timer = new QTimer(this);
    connect(network_change_timer, SIGNAL(timeout()), this, SLOT(SlotNetworkChangeFinished()));

	fourG_switch_timer = new QTimer(this);
	connect(fourG_switch_timer, SIGNAL(timeout()), this, SLOT(SlotFourGChangeFinished()));
    
    //初始化定时器，定时查询网路状态
    timer = new QTimer(this);
    timer->setInterval(100000);
    connect(timer, SIGNAL(timeout()), this, SLOT(checkNetStatus_timeout()));
    timer->start();
    //初始化网络状态
    initNetworkStatus();
}

Network::~Network()
{
	if(keyboard != nullptr)
    {
        keyboard->hidePanel();
        delete keyboard;
    }
    delete ui;
}

bool Network::initFromDB()
{
    SettingSqlite *sql = Setting::Sql_Get();
    //首次安装应用，新机！
    if(!sql->isDatabaseExist()){
        sql->insertDBDataForNetworkSetting(false, false, true);     //新机默认只打开以太网
    }
    
    //默认开启以太网,初始化完后由外部关闭
    setEthernetPower(true);
    is_ethernet_on = true;

    bool switch_4g = sql->getDBDataForFourGSwitch();
    bool switch_wifi = sql->getDBDataForWifiSwitch();
    bool switch_ethernet = sql->getDBDataForEthernetSwitch();
    //互斥
    if(switch_ethernet == true){
        switch_wifi = false;
        switch_4g = false;
    }
    else if(switch_wifi == true){
        switch_ethernet = false;
        switch_4g = false;
    }
    else if(switch_4g == true){
         switch_ethernet = false;
         switch_wifi = false;
    }

    //4G
    set4gPower(switch_4g);          /* 这里未同步mobilestatus */
	if(!fourG_switch_timer->isActive())
		fourG_switch_timer->start(FOURG_SWITCH_WAIT_MS);
    ui->btn_4g->setChecked(switch_4g);
    if(switch_4g)
    {
        ui->btn_4g->setStyleSheet("color:#8f00ff");
        // if(addDefaultDnsTimer->isActive() == false && (switch_ethernet || switch_wifi))
        // {
        //     addDefaultDnsTimer->setSingleShot(true);
        //     addDefaultDnsTimer->start(20000);
        // }
    }
    else    //#8f8f8f
        ui->btn_4g->setStyleSheet("color:#8f8f8f");
    printf("[ %s %d ]----- ------------------------------------ \n",__func__,__LINE__);
    //WIFI
    setWifiPower(switch_wifi);

}

void Network::SlotSaveNetworkInfoWifi()
{
    this->show();
    // if(netinfo_wifi != nullptr)
    // {
    //     delete netinfo_wifi;
    //     netinfo_wifi = nullptr;
    // }
}

void Network::SlotClickNetInfoBackWifi()
{
    this->show();
    // if(netinfo_wifi != nullptr)
    //     delete netinfo_wifi;
}

void Network::SlotSaveNetworkInfoEthernet()
{
//    this->show();
//    if(netinfo_ethernet != nullptr)
//        delete netinfo_ethernet;
}

void Network::SlotClickNetInfoBackEthernet()
{
    this->show();
    // if(netinfo_ethernet != nullptr)
    //     delete netinfo_ethernet;
}

void Network::SlotClickBack()
{
    SettingSqlite *sql = Setting::Sql_Get();
    sql->insertDBDataForNetworkSetting(ui->btn_4g->isChecked(), ui->btn_wifi->isChecked(), ui->btn_ethernet->isChecked());
    sql->insertDBDataForWifi(g_wifiname_connected, g_password_connected);
    hide();
    emit signal_back_network();

}

void Network::checkNetStatus_timeout( )
{
    //刷新WIFI列表, 自动连接WiFi
    updateWifiList();   

    //检查网络是否发生变化，同时也检查网络优先级
    isNetworkChanged();
    
    //更新网络连接状态
    updateLinkStatus();
	
	//4G监控
	fourGMonitor();
    
}

/*
 * 网络切换定时器超时，指明用户切换过网络，并且30s内已不再切换网络
 */
void Network::SlotNetworkChangeFinished()
{
    QString curInterface = getCurUsedInterface();
    if(curInterface.isEmpty()){
        qDebug() << "SlotNetworkChangeFinished: current interface is empty!";
        return;
    }

    //告知mqtt网络已发生改变，重连
    
    qDebug() << "SlotNetworkChangeFinished: emit network change signal, current used interface:" << curInterface;
    
    //停止定时器
    network_change_timer->stop();
}

/*
 * 4G切换定时器超时，指明用户切换过4G，并且5s内已不再切换网络
 */
void Network::SlotFourGChangeFinished()
{
	//停止定时器
    fourG_switch_timer->stop();
	
    if(is_4g_on) {
		if(!is_ppp_alive())
			ppp_start();
		else {
			ppp_stop();
			fourG_switch_timer->start(FOURG_SWITCH_WAIT_MS);
		}
	}
	else {
		ppp_stop();
	}
}

bool Network::isNetworkChanged()
{
	//获取当前默认使用的网卡
    QString cur_interface = getCurUsedInterface();
    if(cur_interface != preUsedInterface)
    {
        preUsedInterface = cur_interface;
		return true;
    }
	return false;
}


void Network::SlotaddDefaultDnsTimer()
{
    Networkpart::getInstance().get4GDNS(dns1_4g,dns2_4g);
    Networkpart::getInstance().addDefaultDns();

}

/*
 * 获取当前系统正在使用的网卡, 同时检查优先级并重置
 * @return 网卡名：ppp0  wlan0  eth0
 */
QString Network::getCurUsedInterface()
{
    QString cur_interface("");
    cur_interface = Networkpart::getInstance().getCurInterface();

    if(cur_interface == QString(INTERFACE_ETHERNET))
    {
        is_eth_connected = true;
        return cur_interface;
    }
    else {
        is_eth_connected = false;       //当前没连接以太网
    }
    
    if(cur_interface == QString(INTERFACE_WLAN))
    {
        is_wifi_using = true;
        return cur_interface;
    }
    else
    {
        is_wifi_using = false;          //当前没连接WIFI
        is_wifi_connected = false;      //当远离WIFI导致断开时，此处可使能自动重连
    }
        
    if(cur_interface == QString(INTERFACE_FOURG))
        is_4g_using = true;
    else
        is_4g_using = false;  

    

    return cur_interface;
}

void Network::initNetworkStatus()
{
    //开启connmanctl服务
    Networkpart::getInstance().startConnman();
    /* 从数据库获取网络开关状态 */
    initFromDB();

}

void Network::setWifiPower(bool status)
{
    ui->btn_wifi->setChecked(status);

    is_wifi_on = status;
    is_wifi_connected = false;
    is_wifi_using = false;
    wifi_connecting = false;
	if(status) {
		char *json_ret = dbserver_wifi_power_set(1);
        if(json_ret != NULL){
            g_free(json_ret);
            // printf("%s: g_free memory...\n", __func__);
        }
        ui->btn_wifi->setStyleSheet("color:#8f00ff");
        ui->btn_scan->show();
        ui->listWidget->show();
        ui->label_scan->show();
        //运行扫描wifi命令
        updateLinkStatus();
        printf("[ %s %d ]----- ------------------------------------ \n",__func__,__LINE__);
	}
	else {
		char *json_ret = dbserver_wifi_power_set(0);
        if(json_ret != NULL){
            g_free(json_ret);
            // printf("%s: g_free memory...\n", __func__);
        }

        ui->btn_wifi->setStyleSheet("color:#8f8f8f");
        ui->btn_wifi->setText("WIFI");
        ui->btn_scan->hide();
        ui->listWidget->hide();

        g_wifiname_connected.clear();
        updateWifiList();
	}

}

void Network::SlotClickWIFI(bool checked)
{
    //开启网络切换定时器
    preInterface = getCurUsedInterface();   //切换网络前记录当前使用的网卡
    if(!network_change_timer->isActive())   //30s内第一次切换，打开定时器
        network_change_timer->start(30000);
    else{                                   //30s内多次切换，重新计时
        network_change_timer->stop();
        network_change_timer->start(30000);
    }
    if(checked)
    {
        ui->btn_4g->setChecked(false);
        ui->btn_4g->setStyleSheet("color:#8f8f8f");

        set4gPower(false);
        setEthernetPower(false);
        Setting::Sql_Get()->insertDBDataForNetworkSetting(false, true, false);
        againwifi = 0;
    }
    setWifiPower(checked);
    Setting::Sql_Get()->insertDBDataForNetworkSetting(ui->btn_4g->isChecked(), checked, ui->btn_ethernet->isChecked());
    isNetworkChanged();
    
    
}

/*
 * 检查网卡是否能接通网络
 * @param interface: 网卡名
 * @return true/false
 */
void Network::checkNetwork(QString interface, int count)
{
    if(pingthread.setThread(interface) == true)
        pingthread.start();

}

void Network::SlotPingFinished(QString interface, QString result)
{
    if(result.contains("ttl=") || result.contains("TTL="))
    {
        if(interface == INTERFACE_ETHERNET)
        {
            if(is_ethernet_on)
            {
                ui->btn_ethernet->setText("以太网(已连接)");
                ui->btn_wifi->setText("WIFI");
                ui->btn_4g->setText("4G");
            }
            is_eth_connected = true;
            is_wifi_using = false;
        }
        else if(interface == INTERFACE_WLAN)
        {
            if(!is_eth_connected)
            {
                ui->btn_ethernet->setText("以太网");
                ui->btn_wifi->setText("WIFI(已连接)");
                ui->btn_4g->setText("4G");
            }
            else{
                ui->btn_wifi->setText("WIFI");
            }
            wifi_connecting = false;
            is_wifi_connected = true;
        }
        else if(interface == INTERFACE_FOURG)
        {
            if(!is_wifi_using && !is_eth_connected && is_4g_on)
            {
                is_4g_restarting = false;      //4G复位标志为false，以便允许4G断网复位
                ui->btn_ethernet->setText("以太网");
                ui->btn_4g->setText("4G(已连接)");
                ui->btn_wifi->setText("WIFI");
                // get4GDNS();
            }
        }

    }
    else {
        if(interface == INTERFACE_ETHERNET)
        {
            is_eth_connected = false;
            if(is_ethernet_on)
                ui->btn_ethernet->setText("以太网(无网络连接)");
            qDebug() << INTERFACE_ETHERNET << "ping fail! trying to add default dns";
            //尝试添加默认dns
            Networkpart::getInstance().addDefaultDns();
        }

        else if(interface == INTERFACE_WLAN)
        {
            if(is_wifi_on)
            {
                ui->btn_wifi->setText("WIFI(无网络连接)");
                if(againwifi == 0)
                    againwifi = 1;   
                // printf("[%s:%d]-----------againwifi = %d\n",__func__,__LINE__,againwifi);          
            }
                
            wifi_connecting = false;
            is_wifi_connected = true;
            is_wifi_using = false;
            qDebug() << INTERFACE_WLAN << "ping fail! trying to add default dns";
            //尝试添加默认dns
            Networkpart::getInstance().addDefaultDns();

            g_wifiname_connected = Networkpart::getInstance().getCurrentConnectedWifi();
            updateWifiList();

            if(againwifi == 1)
            {

                setWifiPower(false);
                setWifiPower(true);
                againwifi = 2;
            }
        }
        else if(interface == INTERFACE_FOURG)
        {
            if(!is_4g_restarting && is_4g_on)
            {
                qDebug() << INTERFACE_FOURG << "ping fail! trying to kill pppd";
				ppp_stop();
                if(!fourG_switch_timer->isActive())
					fourG_switch_timer->start(FOURG_SWITCH_WAIT_MS);
					
                if(is_4g_on)
                    ui->btn_4g->setText("4G(无网络连接)");
                is_4g_using = false;
                is_4g_restarting = true;
            }
        }
    }
}

void Network::updateLinkStatus()
{
    char *json_ret = nullptr;
    g_wifiname_connected = Networkpart::getInstance().getCurrentConnectedWifi();
    QString cur_interface = getCurUsedInterface();
    if(cur_interface == INTERFACE_ETHERNET)
    {
        //以太网， 优先级1
        json_ret = netserver_get_networkip((char *) INTERFACE_ETHERNET);
        if(json_ret != NULL)
        {
            QString linkStatus_str = QString(json_ret);
            g_free(json_ret);
            // printf("%s: g_free memory...\n", __func__);

            QStringList statusList = linkStatus_str.split("\"");
            int index_ipv4 = statusList.indexOf("ipv4");
            QString ipv4_addr = statusList.at(index_ipv4 + 4);
            if(!ipv4_addr.isEmpty())        //linked
            {
                // if(!is_eth_connected)
                    checkNetwork(INTERFACE_ETHERNET, 2);
    //                qDebug() << "eth0 has ip, trying to check its network...";
            }
            else {
                ui->btn_ethernet->setText("以太网");
                is_eth_connected = false;
            }
        }
    }
    else if(cur_interface == INTERFACE_WLAN || isUserLink || wifi_connecting)      //或用户手动连接
    {
        //WIFI，优先级2
        json_ret = netserver_get_networkip((char *) INTERFACE_WLAN);
        if(json_ret != NULL)
        {
            QString linkStatus_str = QString(json_ret);
            g_free(json_ret);
            // printf("%s: g_free memory...\n", __func__);

            QStringList statusList = linkStatus_str.split("\"");
            int index_ipv4 = statusList.indexOf("ipv4");
            QString ipv4_addr;
            if(index_ipv4 >= 0)
                ipv4_addr  = statusList.at(index_ipv4 + 4);
            if(!ipv4_addr.isEmpty())        //linked
            {
                wifi_connecting = false;
                is_wifi_connected = true;
    //            qDebug() << "wifi has ip";
                if(isUserLink)      //用户手动连接
                {
                    if(!g_wifiname_connected.isEmpty())
                    {
                        isUserLink = false;

                        //如果网络页面正在显示，显示连接成功提示
                        if(!this->isHidden() && g_wifiname_connected == g_wifiname)
                        {
                            QString str = "已连接至: ";
                            str.append(g_wifiname_connected);
                            g_password_connected = g_password;
                            // checkNetwork(INTERFACE_WLAN,2);

                            MessageBox msg;
                            msg.setWindowTitle("提示");
                            msg.setText(str);
                            msg.exec();
                        }
                        
                    }
                }
                //检查优先级
                if(!is_eth_connected) {
                    // ui->btn_wifi->setText("WIFI");
                    checkNetwork(INTERFACE_WLAN,2);
//                  qDebug() << "ethernet connected. no need to check wifi's network";
                    // qDebug() << "trying to check wifi's network";
                }
            }
            else {
                ui->btn_wifi->setText("WIFI");
                g_wifiname_connected = "";
                is_wifi_connected = false;
                is_wifi_using = false;
                
                if(isUserLink || wifi_connecting){
                    linkCount++;
                    int timeout = 20 / (timer->interval() / 1000);      //在网络设置界面内超时有效
                    if(timeout == 0){       //不在设置界面，定时器定时时长：100s
                        timeout = 1;        //超时时长 = 定时器时长
                    }
                    if(linkCount > timeout)
                    {
                        qDebug() << "wifi connect timeout!";
                        if(!this->isHidden()){
                            MessageBox msg;
                            msg.setWindowTitle("提示");
                            msg.setText("WIFI连接失败");
                            msg.exec();
                        }
                        isUserLink = false;
                        wifi_connecting = false;
                        ui->btn_wifi->setText("WIFI");
                    }
                    else {
                        ui->btn_wifi->setText("WIFI(连接中)");
                        wifi_connecting = true;
                    }
                }
            }
        }
    }
    else if(cur_interface == INTERFACE_FOURG)
    {
        //4G， 优先级3
        if(!is_eth_connected && !is_wifi_using)
        {
//            qDebug() << "4G is using. trying to check its network" ;
            
            checkNetwork(INTERFACE_FOURG, 10);
        }
        else {
            ui->btn_4g->setText("4G");
            is_4g_using = false;
        }
    }
    else{
        ui->btn_ethernet->setText("以太网");
        ui->btn_4g->setText("4G");
        ui->btn_wifi->setText("WIFI");
        qDebug() << "updateLinkStatus: no default network interface! result:" << cur_interface;
    }

}


void Network::SlotNetserverTimeout()
{
    if(!is_wifi_on){
        //触发机制后，用户手动关wifi？当做异常处理
        if(netserver_monitor->isActive())
            netserver_monitor->stop();
        //重启netserver服务
        Networkpart::getInstance().restartnetserver();
        //重启connmanctl服务
        Networkpart::getInstance().startConnman();

        return;
    }
    QString netserver_result("");
    char *json_ret = Networkpart::getInstance().netserverget((char *)"wifi");
    if(json_ret != NULL){
        netserver_result = QString(json_ret);
        g_free(json_ret);
        // printf("%s: g_free memory...\n", __func__);

        checkNetserver(netserver_result);
    }
    
    //扫描WIFI
    netserver_scan_wifi();
}

void Network::checkNetserver(QString &netservice_result)
{
    static QString last_service_result = QString("");
    static int same_count = 0;

    //如果上一次结果为空，则为第一次初始化，不做比对
    if(last_service_result.isEmpty()){
        last_service_result = netservice_result;
        return;
    }

    if(last_service_result.compare(netservice_result, Qt::CaseSensitive) == 0){
        same_count++;

        //发现可能异常，启动监控定时器
        if(!netserver_monitor->isActive())
            netserver_monitor->start(20000);
        //连续3次返回一模一样的结果，判定netserver已停止服务
        if(same_count >= 3){
            same_count = 0;
            
            //停止定时器
            if(netserver_monitor->isActive())
                netserver_monitor->stop();
            Networkpart::getInstance().restartnetserver();
            //重启connmanctl服务
            Networkpart::getInstance().startConnman();
        }
    }
    else{
        //停止定时器
        if(netserver_monitor->isActive())
            netserver_monitor->stop();
        //netserver服务正常，相同次数归零
        same_count = 0;
        //保存这一次的结果，作为下一次比对的依据
        last_service_result = netservice_result;

    }
}

void Network::updateWifiList()
{
    char *_ret;
    if(!is_wifi_on)
        return;
    _ret = Networkpart::getInstance().netserverget((char *)"wifi");
    if(_ret != NULL)
    {
        QString wifilist_str = QString(_ret);
        g_free(_ret);
        // printf("%s: g_free memory...\n", __func__);
//        qDebug() << wifilist_str ;

        //检查netserver, 必要时将其复位
        if(!netserver_monitor->isActive())
            checkNetserver(wifilist_str);    

        QStringList list = wifilist_str.split("{");       //there is a '\n' at the end of each wifi-key, must be remove before connect

        g_wifilist.clear();
        ui->listWidget->clear();
        QStringList list_item;
        int index;

        //获取dbserver中保存的WiFi信息
		QString json_string("");
		char *json_ret1 = dbserver_network_service_get(NULL);
		if(json_ret1 != NULL){
			json_string = QString(json_ret1);
            g_free(json_ret1);
            // printf("%s: g_free memory...\n", __func__);
        }
        for(QStringList::iterator i=list.begin();i != list.end(); i++)
        {
            if(i->contains("sService"))
            {
                list_item = i->split("\"");
/********************************************************************************/
                index = list_item.indexOf("sName");
                g_wifilist << list_item.at(index+2);    //wifi name
                QString this_wifiname = list_item.at(index+2);
                QString g_wifiname_connected_cp = Networkpart::getInstance().wifiNameCheck(g_wifiname_connected);
                if(this_wifiname == g_wifiname_connected_cp && !g_wifiname_connected_cp.isEmpty())
                {
                    QString name = g_wifiname_connected_cp;
                    name.append("\t(已连接)");
                    ui->listWidget->addItem(name);
                }
                else {
                    if(!this_wifiname.isEmpty())
                        ui->listWidget->addItem(this_wifiname);
                }
/********************************************************************************/
                index = list_item.indexOf("sService");
				QString service = list_item.at(index+2);
				g_wifilist << list_item.at(index+2);		//service
				
				//如果之前保存过此WIFI则重连
                if(json_string.contains(service) && !wifi_connecting && !is_wifi_connected && !isUserLink)
                {
					QString password;
					int favorite = WIFI_FAVORITE;
	    			int autoconnect = WIFI_AUTOCONNECT;
					QStringList infolist = json_string.split("\"");
					int i = infolist.indexOf(service);
					if(i >= 0) {
						password = infolist.at(i+4);
                        if(password.size() >= 8 || password.isEmpty()) {
                            linkCount = 0;
//                            s_applog("wifi: auto connecting to %s\n", this_wifiname.toLatin1().data());
                            qDebug() << "auto connecting to " << this_wifiname << "password:" << password;
                            char *json_ret2 = dbserver_network_service_connect_set((char *)service.toLatin1().data(), (char *)password.toLatin1().data(), &favorite, &autoconnect);
                            if(json_ret2 != NULL){
                                g_free(json_ret2);
                                // printf("%s: g_free memory...\n", __func__);
                            }
//                            ui->btn_wifi->setText("WIFI(连接中)");
                            wifi_connecting = true;
                            g_wifiname = this_wifiname;         //记录下当前连接的wifiname
                            g_password = password;              //当前连接wifi的密码
						}
						else {
							char *json_ret3 = dbserver_network_service_delete((char *)service.toLatin1().data());
                            if(json_ret3 != NULL){
                                g_free(json_ret3);
                                // printf("%s: g_free memory...\n", __func__);
                            }
                        }
					}
					
				}
				
/********************************************************************************/
                index = list_item.indexOf("sSecurity");
                g_wifilist << list_item.at(index+2);    //security
            }
        }

    }
}

void Network::SlotClickScan()
{

    updateWifiList();
}

void Network::SlotSelectWifi(QListWidgetItem *wifiname)
{
	int favorite = WIFI_FAVORITE;
    int autoconnect = WIFI_AUTOCONNECT; 

    isUserLink = true;

    g_wifiname = wifiname->text().remove("\t(已连接)");
    wifiname->setText(g_wifiname);

    int index = g_wifilist.indexOf(g_wifiname);
    wifi_key = g_wifilist.at(index+1);

	//检查是否保存过此WIFI
    QString password = hasSavedThisSsid(g_wifiname);
	if(!password.isEmpty() && !wifi_connecting)
	{
        qDebug() << "User trying to connect a saved wifi:" << g_wifiname;
//        s_applog("wifi: connecting to saved wifi: %s, service: %s, password: %s\n", g_wifiname.toLatin1().data(), wifi_key.toLatin1().data(), password.toLatin1().data());
//        qDebug() << "connecting to saved wifi:" << g_wifiname << wifi_key << password ;
        char *json_ret = dbserver_network_service_connect_set((char *)wifi_key.toLatin1().data(), (char *)password.toLatin1().data(), &favorite, &autoconnect);
        if(json_ret != NULL){
            g_free(json_ret);
            // printf("%s: g_free memory...\n", __func__);
        }
        g_password = password;
		ui->btn_wifi->setText("WIFI(连接中)");
		wifi_connecting = true;
        linkCount = 0;

		ui->listWidget->clearSelection();
		return;
	}

    /**************************用户连接***************************/
    //停止定时器
    if(timer->isActive())
        timer->stop();
    if(wifi_key.contains("_psk"))                     //需要输入密码
    {
        ui->listWidget->hide();
        ui->btn_scan->hide();
        ui->label_scan->hide();
        ui->label_wifiname->setText(g_wifiname);
        ui->widget_input_pwd->show();

    }
    else {                      //无密码
        //重新开始定时器
        if(!timer->isActive())
            timer->start();
        char *json_ret = dbserver_network_service_connect_set((char *)wifi_key.toLatin1().data(), (char *)"", &favorite, &autoconnect);
        if(json_ret != NULL){
            g_free(json_ret);
            // printf("%s: g_free memory...\n", __func__);
        }
        g_password = QString("");
        g_wifiname_connected.clear();
        isUserLink = true;
        ui->btn_wifi->setText("WIFI(连接中)");
        linkCount = 0;
		wifi_connecting = true;
    }

	ui->listWidget->clearSelection();
}

void Network::SlotClickLink()
{
    QString wifi_password;
    wifi_password = ui->lineEdit->text();
    g_password = wifi_password;
	ui->lineEdit->clear();

    //开始连接wifi
    int favorite = WIFI_FAVORITE;
    int autoconnect = WIFI_AUTOCONNECT;
//    s_applog("wifi: connecting to saved wifi: %s, service: %s, password: %s\n", g_wifiname.toLatin1().data(), wifi_key.toLatin1().data(), wifi_password.toLatin1().data());
//    qDebug() << "conneceting to " << g_wifiname << wifi_key << wifi_password ;
    char *json_ret = dbserver_network_service_connect_set((char *)wifi_key.toLatin1().data(), (char *)wifi_password.toLatin1().data(), &favorite, &autoconnect);
    if(json_ret != NULL){
        g_free(json_ret);
        // printf("%s: g_free memory...\n", __func__);
    }
    ui->btn_wifi->setText("WIFI(连接中)");
    g_wifiname_connected.clear();
    isUserLink = true;
    linkCount = 0;
	wifi_connecting = true;

    ui->widget_input_pwd->hide();
    ui->btn_scan->show();
    ui->label_scan->show();
    ui->listWidget->show();
    ui->listWidget->clearSelection();

    //重新开始定时器
    if(!timer->isActive())
        timer->start();
}

void Network::SlotClickCancel()
{
    ui->listWidget->clearSelection();
    ui->listWidget->show();
    ui->btn_scan->show();
    ui->label_scan->show();
    ui->widget_input_pwd->hide();
    //重新开始定时器
    if(!timer->isActive())
        timer->start();
}

//开机默认开4G，用户点击才要改变/userdata/app/com.telpo.face/mobilestatus的值
void Network::SlotClick4G(bool checked)
{
    //开启网络切换定时器
    preInterface = getCurUsedInterface();   //切换网络前记录当前使用的网卡
    if(!network_change_timer->isActive())   //30s内第一次切换，打开定时器
        network_change_timer->start(30000);
    else{                                   //30s内多次切换，重新计时
        network_change_timer->stop();
        network_change_timer->start(30000);
    }
	
    if(checked)
    {
        setEthernetPower(false);
        setWifiPower(false);
        Setting::Sql_Get()->insertDBDataForNetworkSetting(true, false, false);
    }
    ui->btn_4g->setChecked(checked);
    if(checked)
        ui->btn_4g->setStyleSheet("color:#8f00ff");
    else    //#8f8f8f
        ui->btn_4g->setStyleSheet("color:#8f8f8f");


	set4gPower(checked);
    Setting::Sql_Get()->insertDBDataForNetworkSetting(checked,ui->btn_wifi->isChecked(), ui->btn_ethernet->isChecked());
	isNetworkChanged();
}

void Network::set4gPower(bool status)
{
	if(status) {
        is_4g_on = true;
        //如果这时候连着以太网，则需要把dns改回来，
        //20s后，等pppd成功修改/etc/resolv.conf再改回来
        if(is_eth_connected || is_wifi_using)
        {
            if(addDefaultDnsTimer->isActive() == false)
            {
                addDefaultDnsTimer->setSingleShot(true);
                addDefaultDnsTimer->start(20000);
            }
        }
	}
	else {
		ui->btn_4g->setText("4G");
        is_4g_on = false;
        Networkpart::getInstance().addDefaultDns();
	}
    
    is_4g_using = false;
	printf("[ %s %d ]----- ------------------------------------ \n",__func__,__LINE__);
	if(!fourG_switch_timer->isActive())   //3s内第一次切换，打开定时器
        fourG_switch_timer->start(FOURG_SWITCH_WAIT_MS);
    else{                                   //3s内多次切换，重新计时
        fourG_switch_timer->stop();
        fourG_switch_timer->start(FOURG_SWITCH_WAIT_MS);
    }

}

void Network::setEthernetPower(bool status)
{
    ui->btn_ethernet->setChecked(status);
    is_eth_connected = false;
	if(status) {
        is_ethernet_on = true;
		char *json_ret = dbserver_ethernet_power_set(1);
        if(json_ret != NULL){
            g_free(json_ret);
            // printf("%s: g_free memory...\n", __func__);
        }
        ui->btn_ethernet->setStyleSheet("color:#8f00ff");
	}
	else {
        is_ethernet_on = false;
		char *json_ret = dbserver_ethernet_power_set(0);
        if(json_ret != NULL){
            g_free(json_ret);
            // printf("%s: g_free memory...\n", __func__);
        }
        ui->btn_ethernet->setStyleSheet("color:#8f8f8f");
	}
}

void Network::SlotClickEthernet(bool checked)
{
    //开启网络切换定时器
    preInterface = getCurUsedInterface();   //切换网络前记录当前使用的网卡
    if(!network_change_timer->isActive())   //30s内第一次切换，打开定时器
        network_change_timer->start(30000);
    else{                                   //30s内多次切换，重新计时
        network_change_timer->stop();
        network_change_timer->start(30000);
    }
    if(checked)
    {
        set4gPower(false);
        ui->btn_4g->setChecked(false);
        ui->btn_4g->setStyleSheet("color:#8f8f8f");

        setWifiPower(false);
        Setting::Sql_Get()->insertDBDataForNetworkSetting(false, false, true);
    }
    setEthernetPower(checked);

    if(checked)     //以太网开启
    {
        netinfo_ethernet->setInfoType(3);
        netinfo_ethernet->show();

    }
    else            //以太网关闭
    {
		ui->btn_ethernet->setText("以太网");
    }

    Setting::Sql_Get()->insertDBDataForNetworkSetting(ui->btn_4g->isChecked(),ui->btn_wifi->isChecked(), checked);

	isNetworkChanged();
}

QString Network::hasSavedThisSsid(QString ssid)
{
	QString password;
	int index = g_wifilist.indexOf(ssid);

	password.clear();
	if(index >= 0) {
		QString service = g_wifilist.at(index + 1);
		char *json_ret = dbserver_network_service_get(NULL);
        if(json_ret != NULL){
            QString json_string = QString(json_ret);
            g_free(json_ret);
            // printf("%s: g_free memory...\n", __func__);

            if(json_string.contains(service)){
                QStringList infolist = json_string.split("\"");
                int i = infolist.indexOf(service);
                if(i >= 0)
                    password = infolist.at(i+4);
            }
        }
		
	}
	
	return password;
}

void Network::SlotClickPing()
{
	pingtest->setCurrentNetStatus(is_4g_on, is_wifi_connected, is_eth_connected);
	pingtest->show();
}

void Network::SlotPingBack()
{
	this->show();
}

/*
 * 系统开机初始化完后，外部调用此接口来关闭以太网（如果用户之前设置了关闭）
 */
void Network::closeEthernet()
{
    SettingSqlite *sql = Setting::Sql_Get();
    if(!sql->getDBDataForEthernetSwitch())
    {
        setEthernetPower(false);
    }
}

void Network::showEvent(QShowEvent *event)
{
    updateLinkStatus();
    if(timer->isActive())
        timer->stop();
    timer->setInterval(5000);
    timer->start();
}

void Network::hideEvent(QHideEvent *event)
{
    if(timer->isActive())
        timer->stop();
    timer->setInterval(100000);
    timer->start();
}

void Network::fourGMonitor(void)
{
	static int fail_count=0;
	if(!is_4g_on)
		return;
	if(!is_ppp_alive() || !is_ppp_connected()) {
		fail_count += timer->interval()/1000;
	}
	else {
		fail_count = 0;
		is_4g_restarting = false;
	}
		
	//超过120秒后重启4G
	if(fail_count >= 120){
		fail_count = 0;
		ppp_stop();
		Setthingspart::getInstance().resetFourG();
		if(fourG_switch_timer->isActive()) {
			fourG_switch_timer->stop();
		}
		fourG_switch_timer->start(30000);
		
		qDebug() << INTERFACE_FOURG << "check fail! restarting...";
	}
}
