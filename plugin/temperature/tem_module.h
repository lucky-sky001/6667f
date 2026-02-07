#ifndef TEM_MODULE_H
#define TEM_MODULE_H

#include <QWidget>
#include <iostream>
#include <math.h>
#include <QDebug>
using namespace std;

#define TEM_LENGTH 1024//温度总长度
#define LUMINANCE 225 //亮度225~255，颜色的暗淡程度
#define TRANSPARENCY 255//透明度0~255，值越小透明度越高

class  Tem_module : public QWidget
{
    Q_OBJECT

public:
    Tem_module(QWidget *parent = nullptr);
    ~Tem_module();
//*******************************************应用层所需要调用的部分*******************************************
    void SetCalibrationValue(float value);//设置校准系数

    float GetCalibrationValue();//获取当前校准系数

    int Get_Temfireware_Version();//获取固件版本号

    void GetTotalTemValue();//获取1024个测温点

    void Rect(int x0,int y0,int x1,int y1);//传入左上右下坐标值，确定框选范围

    double GetMaxValue();//获取框选范围内最大温度值(机器温度)

    int GetMaxValueCoord_X();//获取框选范围内最大温度值的X坐标

    int GetMaxValueCoord_Y();//获取框选范围内最大温度值的Y坐标

    double GetAmtTemValue();//获取传感器温度值

    double GetEnvTemValue();//获取环境温度值

    double GetBodyTemValue();//获取体温

    double GetAverTemValue();//获取温度平均值

    void GetRGBAValue(int newRGBA[TEM_LENGTH][4]);//获取1024个RGBA值

    void clearRGBA();//清除当前1024个RGBA值

    char* getServiceVersion();  //获取测温服务版本号

    void setLogDisplay(int displayType);	//控制台日志开关

    void Tem_openDevice();//打开测温串口

    void Tem_closeDevice();//关闭测温串口
//*************************************************************************************************************

private:
    double GetTemValue[TEM_LENGTH]={0};//获取总温度值
    double GetRectTemMax[3]={0};//获取范围内最大温度值以及坐标值，0:最大温度值，1:x坐标，2:y坐标
    double GetAmtTem = -1;//获取传感器温度值
    double AverageTem = -1;//50~100平均温度
    double envTem = -1;
    double bodyTem = -1;
    double envTemArray[609] = {0};
    int envTemArraytemp = 0;
    QRect maxRect;

    void GetRGBA(const double *Data);
    int SetRGBA[TEM_LENGTH][4]={{0}};//存放RGBA颜色的数据
    int Lum_ValueMax=LUMINANCE;
    int Transparency=TRANSPARENCY;
    double AverageValue=-1;
    int Tem_Length=TEM_LENGTH;
    void GetAverageTem();
    void GetEnvTem();
    void GetbodyTem();
    int clearTemp = 0;
    int logDisplayType = 0;
};

#endif // TEM_MODULE_H
