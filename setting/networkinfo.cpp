#include "networkinfo.h"
#include "ui_networkinfo.h"
#include "setthingspart/network/dbserver.h"
#include "netserver.h"
#include "setting.h"

#include <iostream>
#include <cstdlib>
#include "messagebox.h"
#include <QStringList>
#include <QPainter>
#include <QStyleOption>
#include <QDebug>

extern "C" { 
    void g_free(void *);
}

NetworkInfo::NetworkInfo(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::NetworkInfo)
{
    ui->setupUi(this);
    setAttribute(Qt::WA_StyledBackground,true);
    setStyleSheet("background: white");
    this->showFullScreen();
    this->hide();
    connect(ui->btn_back, SIGNAL(clicked()),this,SLOT(SlotClickBack()));
    connect(ui->pushButton, SIGNAL(clicked()),this,SLOT(SlotClickSave()));
    connect(ui->comboBox_method, SIGNAL(activated(const QString &)), this, SLOT(SlotInfoMethodChanged(const QString &)));
    connect(&timer, SIGNAL(timeout()), this, SLOT(SlotTimeout()));

    keyboard = new S_QKeyBoard(this);
    keyboard->setMinimumHeight(400);
    keyboard->hide();

    setType = 0;

    //初始化界面，从数据库获取上次保存状态
    if(initFromDB())
    {
        ui->comboBox_method->setCurrentIndex(1);        //0:DHCP  1:手动设置

        ui->lineEdit_ipv4->setEnabled(true);
        ui->lineEdit_gateway->setEnabled(true);
        ui->lineEdit_netmask->setEnabled(true);
        ui->lineEdit_dns1->setEnabled(true);
        ui->lineEdit_dns2->setEnabled(true);
//        ui->pushButton->setEnabled(true);
    }
    else {
        ui->comboBox_method->setCurrentIndex(0);        //0:DHCP  1:手动设置
        initUIInfo();
        timer.start(3000);
        ui->lineEdit_ipv4->setEnabled(false);
        ui->lineEdit_gateway->setEnabled(false);
        ui->lineEdit_netmask->setEnabled(false);
        ui->lineEdit_dns1->setEnabled(false);
        ui->lineEdit_dns2->setEnabled(false);
//        ui->pushButton->setEnabled(false);
    }
}

NetworkInfo::~NetworkInfo()
{
    if(timer.isActive())
        timer.stop();
    if(keyboard != nullptr)
    {
        keyboard->hidePanel();
        delete keyboard;
    }
    delete ui;
}

void NetworkInfo::SlotTimeout()
{
    initUIInfo();
}

void NetworkInfo::initUIInfo()
{
    QString interface = QString("eth0");
    char *json_ret = netserver_get_networkip(interface.toLatin1().data());

    if(json_ret)
    {
        QString ipv4_addr, netmask, dns1, dns2, gateway;
        QString json_info = QString(json_ret);
        g_free(json_ret);
        // printf("%s: g_free memory...\n", __func__);

        QStringList statusList = json_info.split("\"");
        int index_ipv4 = statusList.indexOf("ipv4");
        int index_iPower = statusList.indexOf("iPower");

        if(index_ipv4 >= 0)
        {
            ipv4_addr  = statusList.at(index_ipv4 + 4);
            netmask = statusList.at(index_ipv4 + 4*2);
            gateway = statusList.at(index_ipv4 + 4*3);
        }
        if(index_iPower >= 0)
        {
            dns1 = statusList.at(index_iPower + 4);
            dns2 = statusList.at(index_iPower + 4*2);
        }
        if(ui->comboBox_method->currentText().contains("DHCP"))
        {

            ui->lineEdit_ipv4->setText(ipv4_addr);
            ui->lineEdit_netmask->setText(netmask);
            ui->lineEdit_gateway->setText(gateway);
            ui->lineEdit_dns1->setText(dns1);
            ui->lineEdit_dns2->setText(dns2);
        }
    }
}

/*
 * 从数据库获取上次保存的信息
 * return: true:  手动设置
 *         false: DHCP
 */

bool NetworkInfo::initFromDB()
{
    SettingSqlite *sql = Setting::Sql_Get();
    QString ipv4 = sql->getDBDataForIpAddress();
    QString netmask = sql->getDBDataForSubnetMask();
    QString gateway = sql->getDBDataForGateway();
    QString dns1 = sql->getDBDataForDns();
    QString dns2("");
    if(ipv4.isEmpty())
    {
        char *json_ret = dbserver_network_ipv4_set((char *)"eth0", (char *)"dhcp", NULL, NULL, NULL);
        if(json_ret != NULL){
            g_free(json_ret);
            // printf("%s: g_free memory...\n", __func__);
        }
        return false;
    }

    ui->lineEdit_ipv4->setText(ipv4);
    ui->lineEdit_netmask->setText(netmask);
    ui->lineEdit_gateway->setText(gateway);
    ui->lineEdit_dns1->setText(dns1);

    QString netType = "eth0";
    char *_ret = dbserver_network_dns_set(netType.toLatin1().data(),dns1.toLatin1().data(), dns2.toLatin1().data());
    if(_ret != NULL){
        g_free(_ret);
        // printf("%s: g_free memory...\n", __func__);
    }
    QString method = "manual";
    char *_ret1 = dbserver_network_ipv4_set(netType.toLatin1().data(), method.toLatin1().data(), ipv4.toLatin1().data(), netmask.toLatin1().data(), gateway.toLatin1().data());
    if(_ret1 != NULL){
        g_free(_ret1);
        // printf("%s: g_free memory...\n", __func__);
    }
    return true;
}

void NetworkInfo::setInfoType(int type)
{
    setType = type;
}

void NetworkInfo::setupInfoFrom_dbserver(QString netType)
{
    if(ui->comboBox_method->currentText().contains("DHCP"))
    {
        return;
    }
    QString jsonStr, address, netmask, gateway, dns1, dns2;
    char *json_str = NULL;

    json_str = dbserver_network_ip_get(NULL);
    if(json_str != NULL){
        jsonStr = QString(json_str);
        if(json_str != NULL){
            g_free(json_str);
            // printf("%s: g_free memory...\n", __func__);
        }

        QStringList list = jsonStr.split("{");

        for(int i=2;i<list.length();i++)
        {
            if(list.at(i).contains(netType.toLatin1().data()))
            {
                address = list.at(i).split(",").at(4).split(":").at(1).split("\"").at(1);
                netmask = list.at(i).split(",").at(5).split(":").at(1).split("\"").at(1);
                gateway = list.at(i).split(",").at(6).split(":").at(1).split("\"").at(1);
                dns1 = list.at(i).split(",").at(12).split(":").at(1).split("\"").at(1);
                dns2 = list.at(i).split(",").at(13).split(":").at(1).split("\"").at(1);
                break;

            }
        }
    }
    ui->lineEdit_ipv4->setText(address);
    ui->lineEdit_netmask->setText(netmask);
    ui->lineEdit_gateway->setText(gateway);
    ui->lineEdit_dns1->setText(dns1);
    ui->lineEdit_dns2->setText(dns2);
}

void NetworkInfo::SlotClickBack()
{
    if(timer.isActive())
        timer.stop();
    hide();
    emit signal_back();
}

bool NetworkInfo::checkAddress(QString &address)
{
    bool result = true;     //"true" for fail
    QStringList str = address.split(".");
    if(str.length() == 4)
    {
        if(str.at(0).toInt() <= 255 && str.at(1).toInt() <= 255 && str.at(2).toInt() <= 255 && str.at(3).toInt() <= 255)
            if(str.at(0).toInt() >= 0 && str.at(1).toInt() >= 0 && str.at(2).toInt() >= 0 && str.at(3).toInt() >= 0)
                result = false;
    }
    return result;
}


bool NetworkInfo::editSetSlots(QString &address, QString &netmask, QString &gateway, QString &dns1, QString &dns2)
{
    MessageBox msg;
        if(checkAddress(address)) {
                msg.setWindowTitle("警告");
                msg.setText("无效IP地址！");
                msg.exec();
                return false;
        }

        else if(checkAddress(netmask))
        {
            msg.setWindowTitle("警告");
            msg.setText("无效网络掩码！");
            msg.exec();
            return false;
        }
        else if(checkAddress(gateway))
        {
            msg.setWindowTitle("警告");
            msg.setText("无效网关！");
            msg.exec();
            return false;
        }
        QString netType;
        if(setType == 1)
        {

        }
        else if(setType == 2)
        {
            netType = "wlan0";
            char *json_str1 = dbserver_network_dns_set(netType.toLatin1().data(),dns1.toLatin1().data(), dns2.toLatin1().data());
            if(json_str1 != NULL){
                g_free(json_str1);
            }
            QString method = "manual";
            char *json_str2 = dbserver_network_ipv4_set(netType.toLatin1().data(), method.toLatin1().data(), address.toLatin1().data(), netmask.toLatin1().data(), gateway.toLatin1().data());
            if(json_str2 != NULL){
                g_free(json_str2);
            }
        }
        else if(setType == 3)
        {
            netType = "eth0";
            char *json_str3 = dbserver_network_dns_set(netType.toLatin1().data(),dns1.toLatin1().data(), dns2.toLatin1().data());
            if(json_str3 != NULL){
                g_free(json_str3);
            }

            QString method = "manual";
            char *json_str4 = dbserver_network_ipv4_set(netType.toLatin1().data(), method.toLatin1().data(), address.toLatin1().data(), netmask.toLatin1().data(), gateway.toLatin1().data());
            if(json_str4 != NULL){
                g_free(json_str4);
            }
        }
        return true;
}

void NetworkInfo::SlotClickSave()
{
    MessageBox msg;
    QString address = ui->lineEdit_ipv4->text();           //ipv4
    QString netmask = ui->lineEdit_netmask->text();     //netmask
    QString gateway = ui->lineEdit_gateway->text();     //gateway
    QString dns1 = ui->lineEdit_dns1->text();     //dns1
    QString dns2 = ui->lineEdit_dns2->text();     //dns2

    SettingSqlite *sql = Setting::Sql_Get();
    sql->insertDBDataForEthernet(address, netmask, dns1, gateway);
    if(ui->comboBox_method->currentText().contains("DHCP"))
    {
        if(setType == 3) {
            char *json_ret = dbserver_network_ipv4_set((char *)"eth0", (char *)"dhcp", NULL, NULL, NULL);
            if(json_ret != NULL){
                g_free(json_ret);
            }
            emit signal_saved();

            msg.setWindowTitle("提示");
            msg.setText("已保存");
            msg.exec();
        }
    }
    else {
        if(editSetSlots(address, netmask, gateway, dns1, dns2))
        {
            emit signal_saved();
            msg.setWindowTitle("提示");
            msg.setText("已保存");
            msg.exec();
        }
    }

}

void NetworkInfo::SlotInfoMethodChanged(const QString &cur_text)
{
    if(cur_text == "DHCP")
    {
        timer.start(3000);
        ui->lineEdit_ipv4->setEnabled(false);
        ui->lineEdit_gateway->setEnabled(false);
        ui->lineEdit_netmask->setEnabled(false);
        ui->lineEdit_dns1->setEnabled(false);
        ui->lineEdit_dns2->setEnabled(false);

        ui->lineEdit_ipv4->clear();
        ui->lineEdit_netmask->clear();
        ui->lineEdit_gateway->clear();
        ui->lineEdit_dns1->clear();
        ui->lineEdit_dns2->clear();
    }
    else {
        if(timer.isActive())
            timer.stop();
        //手动设置
        setupInfoFrom_dbserver("eth0");
        ui->lineEdit_ipv4->setEnabled(true);
        ui->lineEdit_gateway->setEnabled(true);
        ui->lineEdit_netmask->setEnabled(true);
        ui->lineEdit_dns1->setEnabled(true);
        ui->lineEdit_dns2->setEnabled(true);
    }
}

void NetworkInfo::showEvent(QShowEvent *event)
{
    if(timer.isActive() == false)
        timer.start();
}

void NetworkInfo::hideEvent(QHideEvent *event)
{
    if(timer.isActive() == true)
        timer.stop();
}
