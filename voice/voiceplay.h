#ifndef VOICEPLAY_H
#define VOICEPLAY_H

#include<unistd.h>
#include <QObject>
#include "setting.h"
#include "voicecommunication.h"

enum TELPO_SZSB_Ringtone{
    CARD =0,
	OPEN_DOOR_SUCESS =1,
	IDENTIFY_FAILURE =2,
	NOMANAGEMENT =3,
    NONACTIVATED =4,
    EMPTYNUMBER =5,
    BECLOSE =6,
    OPENDOORSUCESS_normothermia  = 7,    //开门成功体温正常
    OPENDOORSUCESS_hypothermia = 8,     //开门成功体温异常
    OPENDOORFAIL_hypothermia = 9,                    //开门失败体温异常
    normothermia = 10,                   //识别失败体温正常
    hypothermia = 11,                    //识别失败体温异常
    NOTTransitTime = 12,                   //未到通行时间
    authenticated = 13,                   //核验通过
    Notauthenticated = 14,                   //核验未通过
    qrtimeout = 15                   //二维码失效
};

class Voiceplay : public Abstractvoice
{
    Q_OBJECT
public:

    // virtual void run(){
    //     std::cout << "real BenZ run!" << std::endl;
    // }
    Voiceplay();
    ~Voiceplay();
    bool GetRingtoneStatus();

signals:
    void ChangeIsVoiceSign(const bool index);   

public slots:
    void Ringtone_playback(const char type = 0x01);  	                    //播放语音
    void Ringtone_playback_int(int type);  	                    //播放语音
    void SetIsVoiceSlot(const bool index);
 

private:
    bool is_voice;

};

class VoiceplayFactory : public AbstractvoiceFactory{
public:
    virtual Abstractvoice* CreateRealproduct(){
        return new Voiceplay();
    }
};

#endif