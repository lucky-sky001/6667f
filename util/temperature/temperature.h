#ifndef TEMPERATURE_H
#define TEMPERATURE_H

#include <QObject>
#include <QWidget>
#include <QTimer>
#include "../plugin/temperature/tem_module.h"

#define HIDE_TIME 1000
#define PIX_SIZE 5
#define ENV_THRESHOLD   36.0f

struct TemperatureInfo
{
    double amt_tem_value;                             //模块温度
    double body_tem_value;                            //体温
    double env_tem_value;                             //环境温度
    double aver_tem_value;                            //平均温度
    double max_value;                                 //最高温度
};
Q_DECLARE_METATYPE(TemperatureInfo);

class Temperature : public Tem_module
{
    Q_OBJECT
public:
    explicit Temperature(QWidget *parent = nullptr);
    void StartTemperature();
    void StopTemperature();
    void TemUpdate(const int x0,const int y0,const int x1,const int y1);

signals:
    void TemValueSign(QVariant info);

protected:
    void resizeEvent(QResizeEvent *);
    void paintEvent(QPaintEvent *event);

private slots:
    void TemUpdateSlot();

private:
    QTimer *timer;
    int rgba[1024][4];
    int rect_x1, rect_y1, rect_x2, rect_y2;
    int max_tem_value_x,max_tem_value_y;
};

#endif // TEMPERATURE_H
