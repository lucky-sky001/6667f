#include "mainwidget.h"
#include <QtWidgets>
#include <math.h>
#include <QDebug>
#include <QDateTime>
#include <QThreadPool>


#include "util/aes/qaesencryption.h"

#define setbit(x,y) (x|=(1<<y)) 		//将X的第Y位置1


//RK_Playback *rkplayback = nullptr;
//char *rkplay_buffer = nullptr;
MqttApi *mqttApiThread=nullptr;

MainWidget::MainWidget(QWidget *parent) :
    QWidget(parent)
{

	setStyleSheet("background: transparent");


	this->setObjectName("main_thread");

    adwidget_temp_isOpen = false;


	telpo::FaceLicense license;
	license.onlineActivation();
	license.offlineActivation("./ArcFacePro32.dat");
  
    // 1. 先初始化 UI (ad_widget在这里创建)
	UiInit();
    
    // 2. 后初始化网络 (mqttApiThread在这里创建)
    networkcommInit();
    
	VoipInit();
	WatchDogInit();
    WiegandInit();
	NFCInit();
    QRutilInit();
    doorkeyInit();

	//关门定时
	close_door_timer = new QTimer(this);
	connect(close_door_timer, &QTimer::timeout, this, &MainWidget::CloseDoorSlot);

	//下发照片提示消失
	img_update_timer = new QTimer(this);
	connect(img_update_timer, &QTimer::timeout, this, &MainWidget::UpdateImgSlot);

	qDebug() << this <<"thread_address="<< QThread::currentThread() <<"thread_id="<< QThread::currentThreadId();
	emit GetThreadMsgSign();

    refreshUISlot();
}

MainWidget::~MainWidget()
{

	watch_dog_thread.quit();
	watch_dog_thread.wait();

    voip_thread.quit();
    voip_thread.wait();

    threadForMQTT.quit();
    threadForMQTT.wait();
    
    qrcode_thread.quit();
    qrcode_thread.wait();

	nfc_thread.quit();
	nfc_thread.wait();

    delete OneNet_auth;
    OneNet_auth = NULL;


}

void MainWidget::WatchDogInit()
{
	watch_dog_timer = new QTimer(this);
	connect(watch_dog_timer, &QTimer::timeout, this, &MainWidget::WatchDogSlot);

	watch_dog = new Watchdog();
    watch_dog->moveToThread(&watch_dog_thread);
    connect(&watch_dog_thread, &QThread::finished, watch_dog, &QObject::deleteLater);
	connect(this, SIGNAL(GetThreadMsgSign()),watch_dog, SLOT(GetThreadMsgSlot()));
	watch_dog_thread.setObjectName("watchdog_thread");
	watch_dog_thread.start();

	watch_dog_timer->start(2000);		//喂狗时间（2s）
}

void MainWidget::WatchDogSlot()
{
	QDateTime time = QDateTime::currentDateTime();
	watch_dog->FeedDog(time);
}


/**
 * @brief 初始化 OneNet / MQTT 平台 相关数据
 */
void MainWidget::networkcommInit()
{
    // 这里假设从配置中读到的是GDYD(运行时决定的)
    

    // 程序根据当前配置或环境选择创建者的类型
    if (netconf == "GDYD") {
        // 初始化接入鉴权信息的对象
        factory = new MqttFactory1;
    } else {

        return;
    }
    
    mqttApiThread = new MqttApi();
	mqttApiThread->setMainWidget(this);
    mqttApiThread->moveToThread(&threadForMQTTofONENET);
    threadForMQTTofONENET.setObjectName("threadForMQTTofONENET");

    QObject::connect(mqttApiThread, SIGNAL(AddNewFacePhotoForVisitor(const QString)),
    screenView->master_feature, SLOT(GetFeatureToDBSlot(const QString)), Qt::QueuedConnection);  //队列连接

    QObject::connect(mqttApiThread, SIGNAL(deleteFaceForVisitor(const QString)),
    screenView->master_feature, SLOT(deleteDBDatqOfUser(const QString)), Qt::QueuedConnection);  //队列连接
	connect(mqttApiThread, SIGNAL(FaceParamSign(const int,const int)), this, SLOT(FaceParamSlot(const int,const int)));
	connect(this, SIGNAL(sendfaceinfo(QString, float)), mqttApiThread, SLOT(getfaceinfo(QString,float)));
    connect(set_widget, SIGNAL(IccidSLGNAL(QString)), mqttApiThread, SLOT(IccidSlot(QString)), Qt::QueuedConnection);

    // [修改]：确保 mqttApiThread 创建后再连接信号
    if(ad_widget != NULL) {
        connect(ad_widget, SIGNAL(preafterword()), mqttApiThread, SLOT(AfterWorkPreSlot()), Qt::QueuedConnection);
    }

	//打印线程号
    QObject::connect(this, SIGNAL(GetThreadMsgSign()),mqttApiThread, SLOT(GetThreadMsgSlot()));
    threadForMQTTofONENET.start();
    // 在 y/mainwidget.cpp 的 networkcommInit 函数末尾，mqttApiThread 创建之后：
    if(ad_widget != NULL) {
    connect(ad_widget, SIGNAL(preafterword()), mqttApiThread, SLOT(AfterWorkPreSlot()), Qt::QueuedConnection);
  }

}

void MainWidget::UiInit()
{
/*************************自适应屏幕大小*******************************/
    QDesktopWidget* desktopWidget = QApplication::desktop();
    QRect screenRect = desktopWidget->screenGeometry();             //获取设备屏幕大小
	resize(screenRect.width(),screenRect.height());
	this->showFullScreen();

	window_w = 720;
	window_h = 1600;
	// 背景图片
	bg_label = new QLabel(this);
	bg_label->setGeometry(0,0,screenRect.width(), screenRect.height());
	bg_label->setStyleSheet("border-image:url(/userdata/Image/bg.jpg)");
	bg_label->hide();
	//系统设置类
	set_widget = new Setting(this);
	set_widget->setGeometry(0,0,window_w, window_h);
	connect(set_widget, SIGNAL(ReturnMainViewSign()), this, SLOT(CloseSettingSlot()));
	connect(set_widget->ui_faceparam, SIGNAL(FaceCmpParamSign(const int)), this, SLOT(FaceCmpParamSlot(const int)));
	
	connect(set_widget->ui_faceparam, SIGNAL(FaceRatioSign(const int)), this, SLOT(FaceRatioSlot(const int)));			
	connect(set_widget->ui_display, SIGNAL(SigLedValueChanged(const int)), this, SLOT(LedValueChangedSlot(const int)));
    connect(this, SIGNAL(Sigsetruleparam(bool, bool, bool, int, int)), set_widget->ui_passingcondition, SLOT(setruleparamSlot(bool, bool, bool, int, int)));
    
	if(set_widget->ui_temmesure->graphics->tem_fireware)
        adwidget_temp_isOpen = true;
    else
        adwidget_temp_isOpen = false;

	//广告界面
    ad_widget = ad_widget->getInstance(this, adwidget_temp_isOpen);
    ad_widget->setGeometry(0,0,screenRect.width(), screenRect.height());
	ad_widget->setStyleSheet("background: transparent");
	ad_widget->SetFrameSize(set_widget->ui_temmesure->is_open,set_widget->ui_temmesure->xpos,set_widget->ui_temmesure->ypos,set_widget->ui_temmesure->xlength,set_widget->ui_temmesure->ylength);
	connect(ad_widget, SIGNAL(ShowSettingSignal()), this, SLOT(ShowSettingSlot()));
    

	ad_widget->NoBodyWidgetShow();

	led_value = Setting::Sql_Get()->getDBDataForSystemSetting(2);
	ad_widget->SetPwmLed(led_value);
	ad_widget->SetIsTempInfo(set_widget->ui_temmesure->is_info);
	set_widget->setVisible(false);

    connect(ad_widget,SIGNAL(BodyTemValueSign(const QString)),this,SLOT(sendTemp(const QString)));
    emit getNotopendoor(set_widget->ui_temmesure->is_abnormity);



	//人像类
    // screenView 在这里创建，它会默认盖在之前创建的 ad_widget 上
	screenView = new CameraView(this);
	screenView->SetFaceScore((float)Setting::Sql_Get()->getDBDataForFaceThreshold()/100);
	screenView->SetFaceRatio((float)Setting::Sql_Get()->getDBDataForFaceRatio()/100);
	connect(screenView, SIGNAL(IdentifyResultSignal(QVariant)), this, SLOT(IdentifyResultSlot(QVariant)),Qt::BlockingQueuedConnection);
	connect(screenView,SIGNAL(FaceResultSignal(bool)),this,SLOT(FaceResultSlot(bool)));
	connect(screenView,SIGNAL(BeCloseSignal()),this,SLOT(BeCloseSlot()));
	connect(screenView,SIGNAL(ForeheadSignal(const int,const int,const int,const int)),
			ad_widget,SLOT(ForeheadSlot(const int,const int,const int,const int)));
	connect(set_widget->ui_faceparam,SIGNAL(LivenessChangeSign(const bool)),screenView,SLOT(SetLivenessSlot(const bool)));
	//connect(this,SIGNAL(setNetStatusSignal(char)),ad_widget,SLOT(setNetStatusSlot(char)));
    screenView->SetFrameSize(set_widget->ui_temmesure->is_open,set_widget->ui_temmesure->xpos,set_widget->ui_temmesure->ypos,set_widget->ui_temmesure->xlength,set_widget->ui_temmesure->ylength);
	screenView->SetImgFeature(screenView->master_feature,screenView->visiter_feature);
	screenView->SetLivenessSlot(set_widget->ui_faceparam->GetLivnessStatus());

    QObject::connect(set_widget->ui_faceparam, SIGNAL(mqttClearFeatureRAMSign()),
                    screenView->master_feature, SLOT(ClearFeatureRAMSlot()));
    QObject::connect(set_widget->ui_faceparam, SIGNAL(AddNewFacePhotoForVisitor(const QString)),
                   screenView->master_feature, SLOT(GetFeatureToDBSlot(const QString)), Qt::QueuedConnection);  //队列连接

    connect(this, SIGNAL(GetThreadMsgSign()),screenView->master_feature, SLOT(GetThreadMsgSlot()));
    connect(this, SIGNAL(GetThreadMsgSign()),screenView->visiter_feature, SLOT(GetThreadMsgSlot()));
    
	ad_widget->setStyleSheet("background: transparent");
	screenView->show();
    screenView->update();
    connect(ad_widget,SIGNAL(BodyTemValueSign(const QString)),this,SLOT(sendTemp(const QString)));
    emit getNotopendoor(set_widget->ui_temmesure->is_abnormity);
    printf("[ %s %d ]----- ------------------------------------ \n",__func__,__LINE__);
	//弹窗类
	open_door_del_timer = new QTimer(this);
	connect(open_door_del_timer, &QTimer::timeout, this, &MainWidget::HideOpenDoorSuccessUi);
	

	set_widget->ui_network->closeEthernet(); 			//同步以太网开关

	screenView->visible = true;
	select_widget = NULL;
	img_update_label = NULL;
	tel_label = nullptr;
	welcome_label = nullptr;
	is_play_video = false;
	is_mainview_show = true;

    // [修改]：虽然MainViewShow会处理图层，但这里初始化也做一次保险
    if(ad_widget != NULL) {
        ad_widget->raise();
    }
}


QString MainWidget::callalotable(const QString path)
{
	qDebug()<<"callalotable S"<<path<<endl;
	screenView->master_feature->GetThreadMsgSlot();
	QString msg = screenView->master_feature->sendFeature(path);
	qDebug()<<"callalotable E : "<<msg<<endl;
	return msg;
}

/*****************************************************************
* 名  称：NFCInit
* 功  能: NFC类初始化
* 形  参：无
* 说  明：无
******************************************************************/
void MainWidget::NFCInit()
{

    int co = 0;
    // 这里假设从配置中读到的是GDYD(运行时决定的)
    
	QFile file("/userdata/cfg/nfc.txt" );
	if(!file.exists())
	{
		qDebug()<<"file not exists";
		QString longlatitude = "sanheyi\r\n";
		// file.open( QIODevice::ReadWrite | QIODevice::Text );
		file.open( QIODevice::WriteOnly | QIODevice::Text );
		file.write(longlatitude.toUtf8());
		file.flush();
		file.close();
		system("sync");
		printf("[%s:%d]- --------- file not exists \n",__func__,__LINE__);

	}
	else{
		if(file.open(QIODevice::ReadWrite)){
        nfcconf = file.readAll();
		nfcconf.remove("\n");
		// printf("\n\n\n\n [%d]--- -----nfcconf == %s \n\n\n\n\n",__LINE__,nfcconf.toStdString().data());
        file.close();
    	}
	}

	
    // 程序根据当前配置或环境选择创建者的类型
    if (nfcconf.contains("icCard")) {
        nfcFactory = new icCardFactory;
        co = 1;
    } else if (nfcconf.contains("erheyi")) {
        nfcFactory = new idCardFactory;
        co = 2;
    } else if (nfcconf.contains("sanheyi")) {
        nfcFactory = new ThreeInOneFactory;
        co = 3;
    } 
	// printf("\n\n\n\n [%d]--- -----co == %d \n\n\n\n\n",__LINE__,co);
	nfc_abstract = nfcFactory->CreatenfcRealproduct(2);

	nfc_abstract->moveToThread(&nfc_thread);
	nfc_thread.setObjectName("nfc_thread");
	connect(&nfc_thread, &QThread::finished, nfc_abstract, &QObject::deleteLater);
	//超级sim返回卡类型
	connect(this, SIGNAL(GetThreadMsgSign()),nfc_abstract, SLOT(GetThreadMsgSlot()));
	connect(nfc_abstract, SIGNAL(NFCVisionSign(int)),set_widget->ui_about, SLOT(SetNFCVersionSlot(int)));
    connect(nfc_abstract, SIGNAL(sendidcardInfo(QJsonDocument)), this, SLOT(mainthrecvWithKiDcard(QJsonDocument)), Qt::QueuedConnection);
    connect(nfc_abstract, SIGNAL(sendidcardInfo(QJsonDocument)), set_widget->ui_nfcandopendoor, SLOT(ReadSimCard(QJsonDocument)));
    
	nfc_thread.start();
}

/*****************************************************************
* 名  称：QRutilInit
* 功  能: QR类初始化
* 形  参：无
* 说  明：无
******************************************************************/
void MainWidget::QRutilInit()
{
    int co = 0;
    // 这里假设从配置中读到的是GDYD(运行时决定的)
    

    // 程序根据当前配置或环境选择创建者的类型
    if (qrconf == "GDYD") {
        codeQRFTY = new codeQRFactory;
        co = 1;
    } else if (qrconf == "SHYD") {
        codeQRFTY = new codeQRFactory;
        co = 2;
    } else
        return;

	codeqr = codeQRFTY->CreateRealproduct(nullptr,1000);

	// codeqr = new codeQRutil();
	codeqr->moveToThread(&qrcode_thread);
	qrcode_thread.setObjectName("qrcode_thread");
	connect(&qrcode_thread, &QThread::finished, codeqr, &QObject::deleteLater);
	//超级sim返回卡类型
    connect(codeqr, SIGNAL(sendqrcodeInfo(QJsonDocument)), this, SLOT(mainthrecvWithKiDcard(QJsonDocument)), Qt::QueuedConnection);
    connect(codeqr, SIGNAL(sendqrcodeInfo(QJsonDocument)), set_widget->ui_nfcandopendoor, SLOT(ReadSimCard(QJsonDocument)), Qt::QueuedConnection);
    qrcode_thread.start();
}

/*****************************************************************
* 名  称：VoipInit
* 功 能：和家固话初始化
* 形 参：无
* 说 明：无
******************************************************************/
void MainWidget::VoipInit()
{
    int co = 0;
    // 这里假设从配置中读到的是GDYD(运行时决定的)
    

    // 程序根据当前配置或环境选择创建者的类型
    if (voipconf == "SHYD") {
        voicefactory = new VoiceplayFactory;
        co = 2;
    } 
    else 
        return ;

    voip = voicefactory->CreateRealproduct();

    voip->moveToThread(&voip_thread);
	voip_thread.setObjectName("voip_thread");
    connect(&voip_thread, &QThread::finished, voip, &QObject::deleteLater);
	connect(this, SIGNAL(RingtoneSign(const char)), voip, SLOT(Ringtone_playback(const char)));
    connect(set_widget->ui_display, SIGNAL(VoiceBtChangedSign(const bool)), voip, SLOT(SetIsVoiceSlot(const bool)));
	connect(voip, SIGNAL(ChangeIsVoiceSign(const bool)), set_widget->ui_display, SLOT(ChangeIsVoiceSlot(const bool)));
    connect(this, SIGNAL(TempRingtoneSign(int)), voip, SLOT(Ringtone_playback_int(int)));
    voip->SetIsVoiceSlot(set_widget->ui_display->GetVoiceSwitch());
	voip_thread.start();

}

void MainWidget::CloseDoorSlot()
{
	//control_relay(0);
    //control_relay1(0);
	close_door_timer->stop();
    qDebug()<<"close Door close_door_timer->stop";
}

void MainWidget::LedValueChangedSlot(const int index)
{
	led_value = index;

}

void MainWidget::BeCloseSlot()
{
	if(voip && !voip->GetRingtoneStatus())
	{
		char temp = 0x00;
		setbit(temp,BECLOSE);
		emit RingtoneSign(temp);					
	}
}

void MainWidget::OpenDoorSlot(const char type)
{	
//	qDebug() << "open door " << endl;
	if(voip && !voip->GetRingtoneStatus())
	{
		char temp = 0x00;
		setbit(temp,type);
		// emit RingtoneSign(temp);
	}
	ShowOpenDoorSuccessUi();
	control_relay(1);
    control_relay1(1);
    mqtt_wiegandSLot();
    close_door_timer->start(3*1000);
    qDebug()<<"Open Door close_door_timer->start";
}

void MainWidget::sendTemp(const QString Temp)
{
   //温度传出使用
}
// void MainWidget::getfaceinfo2(QString a,float b){
//  qDebug()<<"aaaaaaaaaaaaaaaaaa:"<<a<<"bbbbbbbbbbbbbbbbbbbb:"<<b<<endl;
// }
void MainWidget::ShowOpenDoorSuccessUi()
{
	if(nullptr != welcome_label)
	{
		delete welcome_label;
		welcome_label = nullptr;
	}
	welcome_label = new QLabel(this);
    welcome_label->setStyleSheet("color:white;background: #46A3FF;font:65px;");
    //QFont ft;
    //ft.setPointSize(18);
    //welcome_label->setFont(ft);
    welcome_label->setAlignment(Qt::AlignCenter);
	welcome_label->setText("打卡成功");
	welcome_label->setGeometry(width()/4+30,height()/2+40,width()/2-60,width()/4-50);
	welcome_label->show();
	open_door_del_timer->start(2000);
}

//add by zhonglx start on 22th June
void MainWidget:: ShowOpenDoorSuccessTempUi(const char type)
{
    if(nullptr != welcome_label)
    {
        delete welcome_label;
        welcome_label = nullptr;
    }
    welcome_label = new QLabel(this);
    welcome_label->setStyleSheet("color:white;background: #46A3FF;font:65px;");
    //QFont ft;
    //ft.setPointSize(18);
    //welcome_label->setFont(ft);
    welcome_label->setAlignment(Qt::AlignCenter);
    if(type == 1)
        welcome_label->setText("开门成功\n体温正常");
    else if(type == 2)
        welcome_label->setText("开门成功\n体温异常");
    else if(type == 3)
        welcome_label->setText("开门失败\n体温异常");
    else if(type ==4)
        welcome_label->setText("识别失败\n体温正常");
    else if(type == 5)
        welcome_label->setText("识别失败\n体温异常");


    welcome_label->setGeometry(width()/4+30,height()/2+40,width()/2-60,width()/4+50);

    welcome_label->show();
    open_door_del_timer->start(2000);

}
//add by zhonglx end on 22th June

void MainWidget::HideOpenDoorSuccessUi()
{
	if(nullptr != welcome_label)
	{
		delete welcome_label;
		welcome_label = nullptr;
		open_door_del_timer->stop();
	}
    
}

/*****************************************************************
* 名  称：IdentifyResultSlots
* 功 能：人脸识别结果通知
* 形 参：无
* 说 明：无
******************************************************************/
void MainWidget::IdentifyResultSlot(QVariant info)
{
	result_info = info.value<ExtractedInfo>();
	char temp = 0x00;
	switch (result_info.discern_status_e)
	{
		case SUCCESS:
            printf("[ %s ],%d -----result_info.identity :%d  result_info.user_id :%s\n",__func__, __LINE__,result_info.identity,result_info.user_id.toStdString().data());
			switch(result_info.identity)
			{
				case MASTER:
					if(ad_widget != NULL)
					{
						ad_widget->WelcomeWidgetShow();
					}
                    //add by zhonglx start on 22th June
                    //OpenDoorSlot();
                    qDebug() << "open door" << endl;
					emit sendfaceinfo(result_info.user_id,result_info.score);
                    OpenDoorSlot();
					break;	
				case VISITER:
					
					break;
				default:
					break;
			}
			qDebug() << "face result :sucess" << endl;
			break;
		case FAIL:
            qDebug() << "face result :fail" << endl;
            if(!voip->GetRingtoneStatus())
            {
                setbit(temp,IDENTIFY_FAILURE);
                emit RingtoneSign(temp);
            }
            if(ad_widget != NULL)
            {
                ad_widget->SorryWidgetShow();
            }

            


			break;
		default:
			break;
	}
}

void MainWidget::SetPassWidget()
{
	select_widget = new SelectWidget(this,1);
	select_widget->SetHeadLabel("安全核验");
    select_widget->setGeometry(0,0,window_w, window_h);
	connect(select_widget,SIGNAL(PhoneCallSign(const QString)),this,SLOT(PasswdSlot(const QString)));
	connect(select_widget, SIGNAL(ReturnMainView()), this, SLOT(MainViewShow()));
	connect(this, SIGNAL(SelectPromptSign(const QString)), select_widget, SLOT(PromptSlot(const QString)));
	select_widget->show();
	is_mainview_show = false;
}

void MainWidget::WiegandInit()
{
    wiegandth = new Wiegand();
}

void MainWidget::MainViewShow()
{
	if(set_widget != NULL && !set_widget->IsHide())
	{
		return;
	}
	qDebug() << "MainWidget::MainViewShow()";
	QObject *obj = qobject_cast<QObject *>(sender());

	bg_label->hide();
	if(select_widget != NULL)
    {
		select_widget->setVisible(false);
        delete select_widget;
        select_widget = NULL;
    }



	if(ad_widget == NULL)
    {
        //广告界面
        ad_widget = ad_widget->getInstance(this, adwidget_temp_isOpen);
		ad_widget->setGeometry(0,0,window_w, window_h);

		connect(ad_widget, SIGNAL(ShowSettingSignal()), this, SLOT(ShowSettingSlot()));
		connect(screenView,SIGNAL(ForeheadSignal(const int,const int,const int,const int)),
			ad_widget,SLOT(ForeheadSlot(const int,const int,const int,const int)));
		ad_widget->SetFrameSize(set_widget->ui_temmesure->is_open,set_widget->ui_temmesure->xpos,
			set_widget->ui_temmesure->ypos,set_widget->ui_temmesure->xlength,set_widget->ui_temmesure->ylength);

        // 如果 ad_widget 在这里被重新创建，mqttApiThread 肯定已经存在了，所以这里连接是安全的
        if (mqttApiThread) {
            connect(ad_widget, SIGNAL(preafterword()), mqttApiThread, SLOT(AfterWorkPreSlot()), Qt::QueuedConnection);
        }

        //connect(this,SIGNAL(setNetStatusSignal(char)),ad_widget,SLOT(setNetStatusSlot(char)));
		ad_widget->SetPwmLed(led_value);
		ad_widget->SetIsTempInfo(set_widget->ui_temmesure->is_info);
		ad_widget->NoBodyWidgetShow(); 
		ad_widget->show();
        connect(ad_widget,SIGNAL(BodyTemValueSign(const QString)),this,SLOT(sendTemp(const QString)));
//add by zhonglx start on 22th June
        emit getNotopendoor(set_widget->ui_temmesure->is_abnormity);
//add by zhonglx end on 22th June
    }

	is_mainview_show = true;
	screenView->visible = true;
	screenView->SetLastResult();
	screenView->setVisible(true);

    // [关键修改]：强制将 screenView 置于底层，将 ad_widget 置于顶层
    // 并结合 cameraview.cpp 中的穿透设置，彻底解决点击失效问题
    screenView->lower(); 

    if(ad_widget != NULL) {
        ad_widget->raise();
    }
}

void MainWidget::FaceResultSlot(bool res)
{
	if(ad_widget == NULL)
	{
		return;
	}
	
	if(res)
	{
//		ShowBubbleSlot(true);
		ad_widget->SomeBodyWidgetShow();
	}
	else
	{

		ad_widget->NoBodyWidgetShow(); 
	}
}

/**
 * @brief 获取当前时间戳
 * * @return 返回当前时间戳
 */
int64_t MainWidget::currentTimeStamp()
{
    // 获取当前时间戳
    QDateTime currentTime = QDateTime::currentDateTime();
    int timeStamp = currentTime.toTime_t();

    return timeStamp;
}

void MainWidget::FaceCmpParamSlot(const int index)		//界面设置人脸阈值
{
	float tmp = index;
	screenView->SetFaceScore(tmp/100);
}

void MainWidget::FaceRatioSlot(const int index)
{
	float tmp = index;
	if (screenView) {
		screenView->SetFaceRatio(tmp/100);				//0~1 参考：默认初始化为0.23
	}
}

void MainWidget::PasswdSlot(const QString index)
{
	if("86337898" == index)
	{
		if(select_widget != NULL)
		{
			select_widget->setVisible(false);
			delete select_widget;
			select_widget = NULL;
		}
		emit getTotalUserNum();
		int sum_num = screenView->master_feature->GetFeatureRAMNum() + screenView->visiter_feature->GetFeatureRAMNum();
		set_widget->ui_faceparam->SetSavedFaces(sum_num);
		set_widget->setVisible(true);
	}else{
		emit SelectPromptSign("密码不正确！");
		select_widget->SetBtEnable(true);
	}
}

void MainWidget::ShowSettingSlot()
{
	screenView->update();
	if(nullptr != welcome_label)
	{
		delete welcome_label;
		welcome_label = nullptr;
	}
	if(ad_widget != NULL)
    {
		ad_widget->setVisible(false);
        delete ad_widget;
        ad_widget = NULL;
    }

	if(select_widget != NULL)
	{
		select_widget->setVisible(false);
        delete select_widget;
        select_widget = NULL;
	}

//	set_widget->setVisible(true);
	SetPassWidget();

	screenView->visible = false;
	screenView->setVisible(false);
}

void MainWidget::CloseSettingSlot()
{
	set_widget->setVisible(false);
	MainViewShow();
	screenView->SetFrameSize(set_widget->ui_temmesure->is_open,set_widget->ui_temmesure->xpos,set_widget->ui_temmesure->ypos,set_widget->ui_temmesure->xlength,set_widget->ui_temmesure->ylength);
}

void MainWidget::adduserSuccessSlot(QString hint)		//提示下发照片成功
{
	if(NULL != img_update_label)
	{
		delete img_update_label;
		img_update_label = NULL;
	}

    img_update_label = new QLabel(this);
    img_update_label->setStyleSheet("color:red;background: transparent;;font:32px");
	//QFont ft;
    //ft.setPointSize(9);
    //img_update_label->setFont(ft);
//    img_update_label->setAlignment(Qt::AlignCenter);	

	QString jiami;
	if(hint.size() > 0)
	{
		jiami = hint.left(hint.size() - 1) + "*";
	}
 //   img_update_label->setText(hint);
	img_update_label->setText(jiami);
	img_update_label->setGeometry(5,(height()-width()*9/16-130),width()/2, 30);
	img_update_label->show();

	img_update_timer->start(5000);
}

void MainWidget::UpdateImgSlot()
{
	if(NULL != img_update_label)
	{
		img_update_timer->stop();
		delete img_update_label;
		img_update_label = NULL;	
	}
}

void MainWidget::RS485Init()
{
    rs485Thread = new RS485();
    rs485Thread->rs485_init(9600);
}

void MainWidget::mqtt_wiegandSLot()
{
    wiegandth->send_wg26(65535);
    wiegandth->send_wg34(65535);
}

void MainWidget::mqtt_SendOpenDoorSLot()
{
    if(voip && !voip->GetRingtoneStatus())
	{
		char temp = 0x00;
		setbit(temp,0x01);
		emit RingtoneSign(temp);
	}
	ShowOpenDoorSuccessUi();
	control_relay(1);
    control_relay1(1);
    mqtt_wiegandSLot();
    close_door_timer->start(3*1000);
    qDebug()<<"mqtt_SendOpenDoorSLot Open Door close_door_timer->start";
}

void MainWidget::doorkeyInit()
{
    doorKey = new DoorKey();

    QObject::connect(doorKey, SIGNAL(doorKey_SendOpenDoor()),      //一键开门发送信号
                     this, SLOT(mqtt_SendOpenDoorSLot()));
    doorKey->start();
}

void MainWidget::refreshUISlot()
{

    if (!is_mainview_show) {
        return;
    }

    if(ad_widget != NULL)
    {
        ad_widget->setVisible(false);
        delete ad_widget;
        ad_widget = NULL;
    }
    qDebug() << "MainWidget::refreshUISlot()--return MainWidget";
    MainViewShow();	
}

void MainWidget::mainthrecvWithKiDcard(QJsonDocument doc)//(QString name,QString idcard)
{
    QString name;
    QString idcard;
    int cardtype;   //1:ic卡  2:cpu  3:超级sim
    QJsonObject obj = doc.object();        //获取对象
    QJsonValue iccard = obj.value("iccard");    //ic+超级sim
    QJsonValue cpucard = obj.value("cpucard");  //cpu卡
    QJsonValue IDcard = obj.value("idcard");    //身份证
    QJsonValue qrutil = obj.value("qrutil");    //二维码
    if(iccard.isObject())
    {
        QJsonObject subobj = iccard.toObject();
        idcard = subobj.value("cardNo").toString();     //卡号
        cardtype = subobj.value("cardType").toInt();    //卡类型：1:ic卡  2:cpu  3:超级sim
        printf("[ %s %d ]----- idcard : %s , cardtype == %d\n",__func__,__LINE__,idcard.toStdString().data(),cardtype);
    }
    else if(cpucard.isObject())
    {
        QJsonObject subobj = cpucard.toObject();
        idcard = subobj.value("cardNo").toString();     //卡号
        cardtype = subobj.value("cardType").toInt();    //卡类型，一般为 2:cpu
        printf("[ %s %d ]----- idcard : %s , cardtype == %d\n",__func__,__LINE__,idcard.toStdString().data(),cardtype);
    }
    else if(IDcard.isObject())
    {
        QJsonObject subobj = IDcard.toObject();
        name = subobj.value("name").toString();                 //姓名，eg:张三
        idcard = subobj.value("cardNo").toString();             //身份证号码
        QString sex = subobj.value("sexall").toString();        //性别
        QString nation1 = subobj.value("nation1").toString();   //民族
        QString bir = subobj.value("bir").toString();           //生日，eg:19940823
        QString add2all = subobj.value("add2all").toString();   //住址，XX路XX花园(楼盘)XX栋XX单元XX号
        QString add1all = subobj.value("add1all").toString();   //住址，XX省XX市XX区XX镇（街道）
        QString iss1 = subobj.value("iss1").toString();         //发证机关
        QString begins = subobj.value("begins").toString();     //有效期，eg:20180901--20230831
        
        printf("[ %s %d ]----- name : %s \n",__func__,__LINE__,name.toStdString().data());
        printf("[ %s %d ]----- idcard : %s \n",__func__,__LINE__,idcard.toStdString().data());
        printf("[ %s %d ]----- sex : %s \n",__func__,__LINE__,sex.toStdString().data());
        printf("[ %s %d ]----- nation1 : %s \n",__func__,__LINE__,nation1.toStdString().data());
        printf("[ %s %d ]----- bir : %s \n",__func__,__LINE__,bir.toStdString().data());
        printf("[ %s %d ]----- add2all : %s \n",__func__,__LINE__,add2all.toStdString().data());
        printf("[ %s %d ]----- add1all : %s \n",__func__,__LINE__,add1all.toStdString().data());
        printf("[ %s %d ]----- iss1 : %s \n",__func__,__LINE__,iss1.toStdString().data());
        printf("[ %s %d ]----- begins : %s \n",__func__,__LINE__,begins.toStdString().data());
    }
    else if(qrutil.isObject())
    {
        QJsonObject subobj = qrutil.toObject();
        QString qrcode = subobj.value("qrcode").toString();
        // printf("[ %s %d ]----- qrcode : %s \n",__func__,__LINE__,qrcode.toStdString().data());
    }

}



void MainWidget::FaceParamSlot(const int type,const int value)
{
	if(type == 0)
	{
		set_widget->ui_faceparam->SetLiveSwitch(value);
	}
	else if(type == 1)
	{
		set_widget->ui_faceparam->SetFace(value);

	}
}