#ifndef GDYDADWIDGET_H
#define GDYDADWIDGET_H

#include <QObject>
#include <QWidget>
#include <QTimer>
#include <QNetworkConfigurationManager>
#include <QLabel>
#include <QPushButton>
#include "util/mqtt-lz/mqttapi.h"
#include "util/mqtt-lz/AfterWorkWorker.h"
// #include "imageviewlabel.h"
// #include "gifwidget.h"
// #include "adplayer/adplayer.h"
#include "util/temperature/temperature.h"
#include <QMutex>

enum UiStatus{ NONE = 1,SOMEBODY = 2,WELCOME = 3,SORRY = 4 };	                    //界面状态
enum AdStatus{ ONLY_M = 0,M_G = 1,G_V = 2,M_V = 3 };                                //广告状态

class gdydadwidget : public QWidget
{
    Q_OBJECT
public:
    explicit gdydadwidget(QWidget *parent = nullptr, bool showTemp = false);
    ~gdydadwidget();
    static gdydadwidget* getInstance(QWidget *parent = nullptr, bool showTemp = false)		//单例模式
    {
        static QMutex admutex;
        if (!_instance) {
            QMutexLocker locker(&admutex);
            if (!_instance) {
                _instance = new gdydadwidget(parent , showTemp);
            }
        }
        return _instance;
    }
	void UpdateAd(bool index);
    void SetIsTempInfo(const bool);
    QString welcomeMsg;
    int pwm_led;

protected:
    void resizeEvent(QResizeEvent *);

public:
    void NoBodyWidgetShow();
    void SomeBodyWidgetShow();
    void WelcomeWidgetShow();
    void SorryWidgetShow();
    void SetFrameSize(const bool is_open,const int x,const int y,const int w,const int h);
    UiStatus ui_status;

public slots:
    void SetmsgLable(QString,qint64);
    void SetPwmLed(const int index);
    void ForeheadSlot(const int l,const int t,const int r,const int b);
    
private slots:
	void UiUpdateSlot();
    void TimeUpdateSlot();
    void ResetUiSlot();
    void NetChange(bool status);
    void logo_bt_slot();
    void logo_bt_pressed();
    void logo_bt_released();
    void TemValueSlot(QVariant info);
    void HideTempValueLabelSlot();
    
    // 【修改点1】将这个函数移到 slots 区域，作为按钮点击的槽函数
    void preafterwordfunction();

    // void VideoAdStartSlot();

signals:
    void preafterword();
    void ShowSettingSignal();
    void SetPlayStatusSign(const bool);
    void BodyTemValueSign(const QString);               //体温结果

private:
    static gdydadwidget *_instance;
    MqttApi *mqttapi;
    void NetConnetStausShow(); 
    
    Temperature *tem;
    AdStatus max_ad_status_e;
    AdStatus half_ad_status_e;
    QNetworkConfigurationManager *ncmger;	//网络连接监控
    
    QPushButton *logo_bt;           // 右上角开发者模式按钮
    
    // 【修改点2】新增：手动下班按钮成员变量
    QPushButton *manualWorkBtn;     

    bool is_net_on;
    QLabel *frame_label;
    QLabel *time_label;
    QLabel *date_label;
    QLabel *sn_label;
    QLabel *faceapp_label;
    QLabel *welcome_label;
    QLabel *temp_value_label;
    QTimer *temp_value_timer;			
    QTimer *bt_timer;
    QTimer *ui_update_timer;				//界面刷新
    bool is_change;
    bool is_temperature;
    bool is_temp_info;
};

#endif // GDYDADWIDGET_H