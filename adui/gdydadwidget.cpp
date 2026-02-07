#include "gdydadwidget.h"
#include "setting/setthingspart/network/networkpart.h"
#include <math.h>
#include <QTimer>
#include <QDateTime>
#include <QDebug>
#include <QPainter>
#include <QPushButton>
#include "setting/setthingspart/systemset/setthingspart.h"
#include<QCoreApplication>
#include "face/commonconfig.h"

extern QMap<QString, QDateTime> lastCheckInTimeMap;
extern MqttApi *mqttApiThread;

gdydadwidget *gdydadwidget::_instance = nullptr;
bool RioDelFromImg(const QPixmap src_img, QPixmap &dst_q_img, const int window_w, const int window_h);

gdydadwidget::gdydadwidget(QWidget *parent, bool showTemp) :QWidget(parent)
{
    setStyleSheet("background: transparent");
    setAttribute(Qt::WA_StyledBackground,true);
    
    // 【关键】跟随父窗口大小
    this->resize(parent->size());

    bool res;
    pwm_led = 120;
    is_change = true;
    connect(mqttApiThread,&MqttApi::workinfo,this,&gdydadwidget::SetmsgLable);
    
    //显示测温
    tem = new Temperature(this);
	tem->hide();
	is_temperature = showTemp;
    frame_label = new QLabel(this);
	frame_label->setStyleSheet("border-image:url(/userdata/Image/frame.png)");
	frame_label->hide();
    connect(tem,SIGNAL(TemValueSign(QVariant)),this,SLOT(TemValueSlot(QVariant)));

    //欢迎回家
    welcome_label = new QLabel(this);
    welcome_label->setStyleSheet("color:white;font:65px");
    welcome_label->setAlignment(Qt::AlignCenter);
    welcome_label->setVisible(false);

    // 【新增】创建手动下班按钮
    manualWorkBtn = new QPushButton("手动下班 ", this);
    manualWorkBtn->setStyleSheet(
        "QPushButton {"
        "background-color: #4CAF50;"   // 绿色背景
        "color: white;"
        "font: 30px;"
        "border: 2px solid #3e8e41;"
        "border-radius: 10px;"
        "}"
        "QPushButton:pressed {"
        "background-color: #2E7D32;"   // 按下变深绿
        "border: 2px solid white;"
        "}"
    );
    connect(manualWorkBtn, &QPushButton::clicked, this, &gdydadwidget::preafterwordfunction);
    manualWorkBtn->show();
    manualWorkBtn->raise(); // 确保在最上层

    //时间
    date_label  = new QLabel(this);
    date_label->setStyleSheet("color:white;font:35px");
    time_label = new QLabel(this);
    time_label->setStyleSheet("color:white;font:65px");
    sn_label  = new QLabel(this);
    sn_label->setStyleSheet("color:white;font:30px");
    sn_label->setText("未认证或已打卡下班");

#ifdef FACE_ENGINE_MV
    // faceapp_label->setText("MV_"+QString("v%1.%2").arg(QCoreApplication::organizationName(), QCoreApplication::applicationVersion()));
#else
    //faceapp_label->setText("HR_"+QString("v%1.%2").arg(QCoreApplication::organizationName(), QCoreApplication::applicationVersion()));
#endif

    temp_value_label = new QLabel(this);
    temp_value_label->setAlignment(Qt::AlignHCenter);
    temp_value_label->setStyleSheet("color:#00A45D;font:38px");//red
    temp_value_label->hide();

    TimeUpdateSlot();
    QTimer *cur_timer = new QTimer(this);
    connect(cur_timer,SIGNAL(timeout()),this,SLOT(TimeUpdateSlot()));
    cur_timer->start(1000*60);

    ncmger = new QNetworkConfigurationManager(this);
	connect(ncmger,SIGNAL(onlineStateChanged(bool)),this,SLOT(NetChange(bool)));
	is_net_on = false;
    if(ncmger->isOnline())
	{
		is_net_on = true;
	}else{
		is_net_on = false;
	}
    logo_bt = NULL;

    ui_status = NONE;
    temp_value_timer = new QTimer(this);
	connect(temp_value_timer, &QTimer::timeout, this, &gdydadwidget::HideTempValueLabelSlot);

    bt_timer = new QTimer(this);
    connect(bt_timer,&QTimer::timeout,this,&gdydadwidget::logo_bt_slot);

    ui_update_timer = new QTimer(this);
    connect(ui_update_timer,&QTimer::timeout,this,&gdydadwidget::UiUpdateSlot);
    ui_update_timer->start(500);
}

gdydadwidget::~gdydadwidget()
{
    Setthingspart::getInstance().setLedBrightness(0); 
    _instance = nullptr;
}

void gdydadwidget::UiUpdateSlot()
{
    if(SOMEBODY == ui_status)
    {
        this->update();
    }
}

// 点击手动下班按钮的响应
void gdydadwidget::preafterwordfunction(){
    qDebug()<<"Pre after work clicked"<<endl;
    
    // 【界面反馈】
    if(manualWorkBtn) {
        manualWorkBtn->setText("提交中...");
        manualWorkBtn->setEnabled(false); // 防止重复点击
        
        // 1秒后恢复按钮状态
        QTimer::singleShot(1000, this, SLOT(restoreBtnText()));
    }
    
    if(sn_label) {
        sn_label->setText("正在提交下班打卡...");
    }

    // 执行业务逻辑
    if(mqttApiThread) {
        mqttApiThread->AfterWorkPreSlot();
    }
}

void gdydadwidget::restoreBtnText()
{
    if(manualWorkBtn) {
        manualWorkBtn->setText("手动下班 ");
        manualWorkBtn->setEnabled(true);
    }
}

void gdydadwidget::TimeUpdateSlot()
{
    QDateTime time = QDateTime::currentDateTime();
    QString str = time.toString("hh:mm");
    time_label->setText(str);
    str = time.toString("MM-dd");
    QString week = time.toString("ddd");
    
    // ... 简化的星期处理逻辑 ...
    if(week.contains("Mon") || week.contains("周一")) week = " 星期一";
    else if(week.contains("Tue") || week.contains("周二")) week = " 星期二";
    else if(week.contains("Wed") || week.contains("周三")) week = " 星期三";
    else if(week.contains("Thu") || week.contains("周四")) week = " 星期四";
    else if(week.contains("Fri") || week.contains("周五")) week = " 星期五";
    else if(week.contains("Sat") || week.contains("周六")) week = " 星期六";
    else if(week.contains("Sun") || week.contains("周日")) week = " 星期日";
    else{
        QString date_str = Networkpart::getCmdResult("date");
        QStringList date_list = date_str.split(QChar(' '));
        if(date_list.size() > 1) week = date_list.at(0);
    }
    
    str += week; 
    date_label->setText(str);
}

void gdydadwidget::ResetUiSlot()
{
    welcome_label->setVisible(false); 
}

void gdydadwidget::resizeEvent(QResizeEvent *)
{
    tem->setGeometry(240,0,32*PIX_SIZE,32*PIX_SIZE);
    temp_value_label->setGeometry(width()-240,80,220,280);
    welcome_label->setGeometry(width()/2-150,(height()-width()*9/16-165),300, 90);

    // 【核心修复】在 resizeEvent 中确保按钮位置正确并置顶
    if(manualWorkBtn) {
        int btnW = 220;
        int btnH = 100;
        // x=20, y = 窗口高度 - 350 (放在 SN 码上方)
        int btnY = this->height() - 350; 
        
        manualWorkBtn->setGeometry(20, btnY, btnW, btnH);
        manualWorkBtn->raise(); // 必须置顶
    }
    
    NetConnetStausShow(); // 这里面也会重置 logo_bt 的位置
}

void gdydadwidget::NoBodyWidgetShow()                           //检测到无人
{
    // 【关键】把自己提到最前，防止被 ScreenView 遮挡
    this->raise();

    ui_status = NONE;
    is_change = true;

   if(logo_bt != NULL)
   {
       logo_bt->setVisible(true);
       logo_bt->raise(); // 必须置顶
   }
   
   if(manualWorkBtn) {
       manualWorkBtn->setVisible(true);
       manualWorkBtn->raise(); // 必须置顶
   }

    welcome_label->setVisible(false);
    frame_label->hide();
    date_label->setGeometry(20,0,230,90);
    time_label->setGeometry(width()-date_label->width()-220,50,230,90);
    sn_label->setGeometry(20,height()-210,width()-100,200);
    Setthingspart::getInstance().setLedBrightness(0); 

    if(is_temperature)
    {
        tem->StopTemperature();
    }
}

void gdydadwidget::SomeBodyWidgetShow()                         //检测到有人
{
    // 【关键】把自己提到最前
    this->raise();

    ui_status = SOMEBODY;
    is_change = true;

    if(logo_bt != NULL)
    {
        logo_bt->setVisible(true);
        logo_bt->raise(); // 必须置顶
    }
    
    if(manualWorkBtn) {
        manualWorkBtn->setVisible(true);
        manualWorkBtn->raise(); // 必须置顶
    }

    if(is_temperature)
    {
        frame_label->show();
    }
    date_label->setGeometry(20,0,230,90);
    time_label->setGeometry(width()-date_label->width()-220,50,230,90);
    Setthingspart::getInstance().setLedBrightness(pwm_led); 
    
    update();
}

void gdydadwidget::WelcomeWidgetShow()                          //识别成功
{   
    welcome_label->setVisible(false);
    ui_status = WELCOME;  
}

void gdydadwidget::SorryWidgetShow()                            //识别失败
{
    welcome_label->setText("识别失败");
    ui_status = SORRY;
    welcome_label->setVisible(true);
    this->update();
}

void gdydadwidget::NetConnetStausShow()
{		
    if(logo_bt != NULL)
    {
        delete logo_bt;
        logo_bt = NULL;
    }

    logo_bt = new QPushButton(this);
    connect(logo_bt, SIGNAL(pressed()), this, SLOT(logo_bt_pressed()));
    connect(logo_bt, SIGNAL(released()), this, SLOT(logo_bt_released()));
    
    // 右上角按钮位置：宽度-300, y=20
    logo_bt->setGeometry(width()-300,20,280,50);

	if(is_net_on)
	{
		logo_bt->setStyleSheet("border-image:url(/userdata/Image/logo.png);border:none");
	}else{
		logo_bt->setStyleSheet("border-image:url(/userdata/Image/blue_logo.png);border:none");
	}
    logo_bt->show();
   
   // 【关键】置顶，修复右上角无法点击的问题
   logo_bt->raise();
}

void gdydadwidget::NetChange(bool status){
	is_net_on = status;
	NetConnetStausShow();
}

void gdydadwidget::SetPwmLed(const int index)
{
    pwm_led = index;
}

void gdydadwidget::logo_bt_slot()
{
    logo_bt->setEnabled(false);
    bt_timer->stop();
    emit ShowSettingSignal();
}

void gdydadwidget::logo_bt_pressed()
{
    printf("logo_bt_pressed\n");
    bt_timer->start(1000);
}

// 释放
void gdydadwidget::logo_bt_released()
{
    bt_timer->stop();
}

void gdydadwidget::SetFrameSize(const bool is_open,const int x,const int y,const int w,const int h)
{
    int y_ = y;
    if(y_ <  0) y_ = 0;
    int h_ = h+50;
    if(h_ > 1280) h_ = 1280; 
    
    if(is_temperature) is_temperature = is_open;
    frame_label->setGeometry(x,y_,w,h_);
}

void gdydadwidget::ForeheadSlot(const int l,const int t,const int r,const int b)
{
    if(is_temperature)
    {
        tem->TemUpdate(l,t,r,b);
    } 
}

void gdydadwidget::TemValueSlot(QVariant info)
{
    TemperatureInfo result_info;
    result_info = info.value<TemperatureInfo>();

    temp_value_label->setStyleSheet("color:red;font:38px");
    
    QString body_tem_value = QString::number(result_info.body_tem_value,'f',1);
    // ... 省略部分格式化代码 ...
    
    QString str = body_tem_value+"℃";
    if(is_temp_info) {
        // 简写，如果需要详细信息可加回
        str = "体温：" + body_tem_value + "℃";
    }

    emit BodyTemValueSign(body_tem_value);
    temp_value_label->setText(str);
    temp_value_label->show();
    if(!temp_value_timer->isActive())
    {
        temp_value_timer->start(2000);
    }
}

void gdydadwidget::HideTempValueLabelSlot()
{
    if(temp_value_timer->isActive())
    {
        temp_value_timer->stop();
    }
    temp_value_label->hide();
}

void gdydadwidget::SetIsTempInfo(const bool index)
{
    is_temp_info = index;
}


void gdydadwidget::SetmsgLable(QString msg,qint64 time){
    if(time!=-1&&time!=0){
        sn_label->setText("已打卡上班 "+msg+" "+QString::number(time));
    }
    qDebug()<<"SetmsgLable msg : "<<msg<<endl;
    sn_label->setText(msg);
}