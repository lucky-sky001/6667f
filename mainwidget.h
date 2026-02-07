/*****************************************************************
* 模块名  称：mainwidget.h mainwidget.cpp
* 模块说明：主界面逻辑实现与显示
* 模块功能：无
* 使用说明：无
******************************************************************/
#ifndef MAIMWIDGET_H
#define MAIMWIDGET_H

#include <QWidget>
#include <QPushButton>
#include <QLabel>
#include <QProcess>
#include "cameraview.h" 
#include "voice/selectwidget.h"
#include "watchdog.h"
#include "plugin/idCard/pcscutil.h"
#include "setting/setting.h"
// add by liyk start
#include "plugin/relay/relay.h"
#include "util/mqtt/mqttcommand.h"
#include "util/mqtt-lz/mqttapi.h"
// add by liyk end

#include "plugin/wiegand/wiegand.h"
#include "plugin/rs485/rs485.h"

#include "plugin/doorKey/doorkey.h"

#include "netcommunication.h"
#include "plugin/qrutil/codeqrutil.h"
#include "plugin/idCard/idcard.h"
#include "plugin/idCard/threeinone.h"

#include "voice/voiceplay.h"
#include "voice/voicecommunication.h"

#include "adui/gdydadwidget.h"
#include "plugin/qrutil/qrcommunication.h"

#include "../include/face/face_license.h"
class MainWidget : public QWidget
{
    Q_OBJECT

public:
    explicit MainWidget(QWidget *parent = nullptr);
    ~MainWidget();
	void Init();
    QString callalotable(const QString);
	

public slots:
    void sendTemp(const QString);

signals:
	void GetThreadMsgSign();

	void SelectPromptSign(const QString str);
	void RingtoneSign(const char type = 0x00);

    void TempRingtoneSign(int type);
	void sendfaceinfo(QString,float);
	/**
	 * @brief 通知 MQTT 上报通行记录 
	 * 
	 * @param QString captureImage 抓拍的人脸图片的保存地址
	 * @param int checkRes 检测结果  # 1 识别正确 2 不确定 3 否定 4 未知 #
	 * @param QString imageCode 人脸底库图片编码
	 * @param int passRes 是否放行  # 1 是 2 否 3 未知 #
	 * @param int passType 通行方式  # 1 刷脸 2 刷卡 3 二维码 4 身份证 5 云对讲 #
	 * @param float score 图片对比相似度
	 * @param QString userId (槽函数接收到该数据后，要转换为 int64_t)
	 * @param int type 来访人员身份
	 */
	void uploadPassRecord(QString, int, QString, int, int, float, QString, int);





	void getTotalUserNum();

	void getNotopendoor(bool);
	void PollCallNowSign(const QString,int);
	void settemperature(QString,QString,int);
	void Sigsetruleparam(bool, bool, bool, int,int);
	void setNetStatusSignal(char);

	void AddNewFacePhotoForVisitor(const QString);
 
 
private slots:
	void WatchDogSlot();
	void HideOpenDoorSuccessUi();
	void BeCloseSlot();	
	void PasswdSlot(const QString index);
	void FaceCmpParamSlot(const int index);
	void FaceRatioSlot(const int index);
	void ShowSettingSlot(); 
	void CloseSettingSlot();
	void refreshUISlot();  // 刷新广告获取
	void MainViewShow();										//主界面显示
	void FaceResultSlot(bool res);								//检测人脸结果
	void IdentifyResultSlot(QVariant info);						//身份识别结果
	void CloseDoorSlot();										//关门计时
	void UpdateImgSlot();										//下发图片提醒计时
	void OpenDoorSlot(const char type = 0x01);

	void LedValueChangedSlot(const int index);
	void adduserSuccessSlot(QString);  // 新增人员成功
    void mqtt_wiegandSLot();
    void mqtt_SendOpenDoorSLot();
	void FaceParamSlot(const int type,const int value);

	void mainthrecvWithKiDcard(QJsonDocument);

private:
	// 初始化 MQTT 相关数据
	void UiInit();
	void VoipInit();
	void NFCInit();
	void WatchDogInit();
	void SetPassWidget();
	void WiegandInit();

    void networkcommInit(); //平台初始化


	std::string netconf = "GDYD";
	std::string voipconf = "SHYD";
	QString nfcconf = "sanheyi";
	std::string qrconf = "SHYD";

	gdydadwidget *ad_widget;
	// shydadwidget *ad_widget;				//广告界面


	CameraView *screenView;					//人脸界面
	SelectWidget *select_widget;	
	QLabel *welcome_label;
	QLabel *tel_label;

	AbstractvoiceFactory* voicefactory;
	Abstractvoice *voip;                       //合家固话
	QThread voip_thread;					//合家固话线程体

	Setting *set_widget;

	QTimer *open_door_del_timer;

	int window_w;							//屏幕宽
	int window_h;							//屏幕高
	QList<QString> multi_floor_lst;         // 超过三级结构时用到
	QTimer *close_door_timer;				//关门定时
	QTimer *identify_fail_timer;			//识别失败定时
	bool is_maneger;	
	QLabel *img_update_label;
	QLabel *bg_label;
	QTimer *img_update_timer;
	QTimer *watch_dog_timer;
	Watchdog *watch_dog;
    QThread watch_dog_thread;
	bool door_is_open;
	bool is_fail_voice;
	bool is_play_finish;
	int led_value;
	bool is_play_video;
	ExtractedInfo result_info;
	bool is_mainview_show;


	// 创建与 MQTT 服务器建立连接的线程
	QThread threadForMQTT;
	MqttCommand *mqttCmdThread;
    QThread threadForMQTTofONENET;

    AbstractFactory* factory;
    Abstractnetwork* OneNet_auth;
    QThread threadForNetworkComm;



	int floorNum;
	QString parentId;

	void ShowOpenDoorSuccessUi();
    void ShowOpenDoorSuccessTempUi(const char);
	int64_t currentTimeStamp();



	QThread qzxing_thread;
	QTimer *judge_qzxing_timer;

	

	RS485 *rs485Thread;
    void RS485Init();
    Wiegand *wiegandth;

    bool adwidget_temp_isOpen;



    void doorkeyInit();
    DoorKey *doorKey;

	void QRutilInit();
	
	QThread nfc_thread;


	AbstractNFCFactory *nfcFactory;
	AbstractNFC *nfc_abstract;


	QThread qrcode_thread;
	AbstractQRFactory *codeQRFTY;
	AbstractQR	*codeqr;



	

};

#endif // MAIMWIDGET_H
