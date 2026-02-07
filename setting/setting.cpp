#include "setting.h"
#include "ui_Setting.h"
#include "ui_about.h"
#include "ui_display.h"
#include "about.h"
#include "network.h"
#include "ui_network.h"
#include "faceparam.h"
#include "ui_faceparam.h"
#include "ui_temmesure.h"
#include "ui_nfcandopendoor.h"
#include <string>

#include <QPainter>
#include <QStyleOption>
#include <QVBoxLayout>
#include <iostream>
#include <QDebug>

Setting::Setting(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::Setting)
{
    ui->setupUi(this);
    setAttribute(Qt::WA_StyledBackground,true);
    setStyleSheet("background: white");

    ui_about = new About(this);
    connect(ui_about, SIGNAL(signal_back_about()), this, SLOT(subPage_back_about()));

    ui_network = new Network(this);
    connect(ui_network, SIGNAL(signal_back_network()), this, SLOT(subPage_back_network()));

    ui_faceparam = new FaceParam(this);
    connect(ui_faceparam, SIGNAL(signal_back_face()), this, SLOT(subPage_back_face()));

    ui_display = new Display(this);
    connect(ui_display, SIGNAL(signal_back_display()), this, SLOT(subPage_back_display()));

    ui_temmesure = new TemMesure();
    connect(ui_temmesure, SIGNAL(signal_back_temmesure()), this, SLOT(subPage_back_temmesure()));
    TempVersion(ui_temmesure->graphics->tem_fireware);
    TempServiceVersion(ui_temmesure->graphics->tem_service);

    ui_nfcandopendoor = new NFCandOpenDoor();
    connect(ui_nfcandopendoor, SIGNAL(signal_back_nfcandopendoor()), this, SLOT(subPage_back_nfcandopendoor()));

    ui_passingcondition = new PassingCondition();//通行条件
    connect(ui_passingcondition, SIGNAL(signal_back_passingcondition()), this, SLOT(subPage_back_passingcondition()));//

    ui_relayManage = new RelayManage();
    connect(ui_relayManage, SIGNAL(signal_back()), this, SLOT(subPage_back_relayManage()));//
    ui_wgManage =  new WgManage();
    connect(ui_wgManage, SIGNAL(signal_back()), this, SLOT(subPage_back_wgManage()));//
    ui_rs485Manage =  new Rs485Manage();
    connect(ui_rs485Manage, SIGNAL(signal_back()), this, SLOT(subPage_back_rs485Manage()));//

    ui_admindebug = new AdminDebug();
    connect(ui_admindebug,SIGNAL(subPage_back_admindebugManage()),this,SLOT(subPage_back_admindebugManage()));

    connect(ui->btn_About,SIGNAL(clicked()),this, SLOT(SlotClickAbout()));

    connect(ui->btn_netSetting,SIGNAL(clicked()),this, SLOT(SlotClickNetwork()));

    connect(ui->btn_faceParam,SIGNAL(clicked()),this, SLOT(SlotClickFaceParam()));

    connect(ui->btn_displaySetting,SIGNAL(clicked()),this, SLOT(SlotClickDisplaySetting()));

    connect(ui->btn_TemMesure,SIGNAL(clicked()),this, SLOT(SlotClickTemMesure()));

    connect(ui->btn_back, SIGNAL(clicked()), this, SLOT(SlotClickExit()));

    connect(ui->btn_nfcandopendoor, SIGNAL(clicked()), this, SLOT(SlotClickNFCandOpenDoor()));

    connect(ui->btn_ydsetting,SIGNAL(clicked()),this, SLOT(SlotClickpassingcondition()));

    connect(ui->btn_relayManage,SIGNAL(clicked()),this, SLOT(SlotClickrelayManage()));
    connect(ui->btn_wgManage,SIGNAL(clicked()),this, SLOT(SlotClickwgManage()));
    connect(ui->btn_rs485,SIGNAL(clicked()),this, SLOT(SlotClickrs485Manage()));
    connect(ui->btn_admindebug,SIGNAL(clicked()),this, SLOT(SlotClickadmindebugManage()));
    ui->btn_rs485->hide();
    ui->btn_nfcandopendoor->hide();
    ui->btn_TemMesure->hide();
    ui->btn_wgManage->hide();
}

Setting::~Setting()
{
    if(ui_temmesure)
    {
        delete ui_temmesure;
    }
    delete ui;
}

void Setting::subPage_back_about()
{
    this->show();
}
void Setting::subPage_back_network()
{
    this->show();
}

void Setting::subPage_back_face()
{
    this->show();
}
void Setting::subPage_back_display()
{
    this->show();
}

void Setting::subPage_back_temmesure()
{
    this->show();
}

void Setting::subPage_back_nfcandopendoor()
{
    this->show();
}

void Setting::subPage_back_passingcondition()
{
    this->show();
}

void Setting::subPage_back_wgManage()
{
    this->show();
}

void Setting::subPage_back_rs485Manage()
{
    this->show();
}

void Setting::subPage_back_admindebugManage()
{
    this->show();
}

void Setting::subPage_back_relayManage()
{
    this->show();
}

void Setting::SlotClickAbout()
{
    ui_about->show();
}

void Setting::SlotClickNetwork()
{
    ui_network->show();
}

void Setting::SlotClickFaceParam()
{
    ui_faceparam->show();
}

void Setting::SlotClickDisplaySetting()
{
    ui_display->show();
}

void Setting::SlotClickTemMesure()
{
    usleep(50*1000);
    ui_temmesure->show();
}

void Setting::SlotClickNFCandOpenDoor()
{
    ui_nfcandopendoor->clearLineEdit();
    ui_nfcandopendoor->show();
}

void Setting::SlotClickrelayManage()
{
    ui_relayManage->show();
}

void Setting::SlotClickadmindebugManage()
{
    ui_admindebug->show();
}

void Setting::SlotClickwgManage()
{
    ui_wgManage->show();
}

void Setting::SlotClickrs485Manage()
{
    ui_rs485Manage->show();
}

void Setting::SlotClickpassingcondition()
{
    ui_passingcondition->show();
}

void Setting::SlotClickExit()
{
	qDebug() << "Setting按键返回";
    emit ReturnMainViewSign();
}

void Setting::resizeEvent(QResizeEvent *)
{
    ui_display->setGeometry(0,0,width(), height());
    ui_faceparam->setGeometry(0,0,width(), height());
    ui_network->setGeometry(0,0,width(), height());
    ui_about->setGeometry(0,0,width(), height());
    ui_temmesure->setGeometry(0,0,width(), height());
    ui_nfcandopendoor->setGeometry(0,0,width(), height());
}

bool Setting::IsHide()
{
    bool res = true;
    res = this->isHidden() & \
            ui_display->isHidden() & \
            ui_faceparam->isHidden() & \
            ui_network->isHidden() & \
            ui_about->isHidden() & \
            ui_temmesure->isHidden();
    return res;
}

void Setting::TempVersion(const int version)
{
    if(!version)
    {
        ui->btn_TemMesure->setEnabled(false);
        ui_temmesure->InitTemperature();
    }else{
        QString tem_v = "V" + QString::number(version);
        ui_about->setTemMesureVersion(tem_v);
    }
}

void Setting::TempServiceVersion(const QString version)
{
        ui_about->setTemServiceMesureVersion(version);

}
