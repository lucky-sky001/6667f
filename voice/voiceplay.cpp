#include "voiceplay.h"
#include <cstdlib> 
#include <cstdio>
#include <cstring>

static bool ringtone = false;

static void SleepMs(int msecs) {
  struct timespec short_wait;
  struct timespec remainder;
  short_wait.tv_sec = msecs / 1000;
  short_wait.tv_nsec = (msecs % 1000) * 1000 * 1000;
  nanosleep(&short_wait, &remainder);
}


static int Ringtone_ask(int type)
{
	char tmp[320];
	//FILE * file;
	char filename[100];
	// 初始化为空，防止 default 分支使用未初始化的 filename
	memset(filename, 0, sizeof(filename)); 

	switch(type){
		case OPEN_DOOR_SUCESS :
			strcpy(filename,"/userdata/ringtone/opendoorsucess.wav");
			break;
		case IDENTIFY_FAILURE :
			strcpy(filename,"/userdata/ringtone/identifyfailure.wav");
			break;
		case NOMANAGEMENT :
			strcpy(filename,"/userdata/ringtone/nomanagement.wav");
			break;
		case NONACTIVATED :
			strcpy(filename,"/userdata/ringtone/nonactivated.wav");
			break;
		case EMPTYNUMBER :
			strcpy(filename,"/userdata/ringtone/emptynumber.wav");
			break;
		case BECLOSE :
			strcpy(filename,"/userdata/ringtone/beclose.wav");
			break;	
		case CARD :
			strcpy(filename,"/userdata/ringtone/beep.wav");
			break;
	    case OPENDOORSUCESS_normothermia :    //开门成功体温正常
	        strcpy(filename,"/userdata/ringtone/opendoorsuccessnormothermia.wav");
	        break;
	    case OPENDOORSUCESS_hypothermia :      //开门成功体温异常
	        strcpy(filename,"/userdata/ringtone/opendoorsuccesshypothermia.wav");
	        break;
	    case OPENDOORFAIL_hypothermia :                     //开门失败体温异常
	        strcpy(filename,"/userdata/ringtone/opendoorfailhypothermia.wav");
	        break;
	    case normothermia :                  //识别失败体温正常
	        strcpy(filename,"/userdata/ringtone/normothermia.wav");
	        break;
        case hypothermia :                   //识别失败体温异常
            strcpy(filename,"/userdata/ringtone/hypothermia.wav");
        break;
	    case NOTTransitTime :
            strcpy(filename,"/userdata/ringtone/notTransitTime.wav");
	        break;
		case authenticated :
			strcpy(filename,"/userdata/ringtone/authenticated.wav");
			break;
    	case Notauthenticated :
			strcpy(filename,"/userdata/ringtone/notauthenticated.wav");
			break;
		case qrtimeout :
			strcpy(filename,"/userdata/ringtone/qrtimeout.wav");
			break;
		default:
			// 如果进入这里，filename 为空，下面不应该执行播放
			break;	
	}

	// 增加判断：只有 filename 有内容时才播放，防止乱码或无声时的错误调用
	if (strlen(filename) > 0) {
		char cmd[200];
		strcpy(cmd,"aplay ");
		strcat(cmd,filename);
		// 加上 & 让其后台播放，或者保持原样阻塞播放（原代码是阻塞的）
		// strcat(cmd, " &"); 
		
		SleepMs(300); // 这里的延时可能是为了防止连续播放冲突
		system(cmd);
	}
	
	return 0;
}

Voiceplay::Voiceplay()
{
	// ============================================================
	// 【新增】音频通道与音量初始化
	// ============================================================
	// 1. 设置播放路径为 SPK_HP (混合通道)，确保喇叭有声音
	system("amixer set 'Playback Path' SPK_HP");
	
	// 2. 将主音量和数字音量设置为 100%
	system("amixer set Master 100%");
	system("amixer set Digital 100%");
	// ============================================================

	is_voice = true;
	printf("[ %s %d ]-----  --- \n",__func__,__LINE__);
}

Voiceplay::~Voiceplay()
{

}


bool Voiceplay::GetRingtoneStatus()
{
	return ringtone;
}

void Voiceplay::Ringtone_playback(const char type)
{	
	
	if(ringtone || !is_voice)
	{
		return;
	}

	ringtone = true;
	char temp;
	for(int i = 0;i< 7 ;i++)
	{
		if((type >> i) & 0x01)
		{
			Ringtone_ask(i);
			break;
		}
	}
	ringtone = false;
}

void Voiceplay::Ringtone_playback_int(int type)
{
	if(ringtone || !is_voice)
	{
		return;
	}

	ringtone = true;
	Ringtone_ask(type);

	ringtone = false;
}

void Voiceplay::SetIsVoiceSlot(const bool index)
{
	is_voice = index;
	printf("[ %s %d ]-----  --- \n",__func__,__LINE__);
	emit ChangeIsVoiceSign(is_voice);
}