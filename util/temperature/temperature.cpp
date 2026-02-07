#include "temperature.h"
#include <QPaintEvent>
#include <QPainter>
#include <QDebug>

Temperature::Temperature(QWidget *parent) :Tem_module(parent)
{
    setStyleSheet("background: transparent");
    setAttribute(Qt::WA_StyledBackground,true);

    timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, &Temperature::TemUpdateSlot);

    rect_x1 = 0;
    rect_y1 = 0;
    rect_x2 = 10;
    rect_y2 = 10;
    max_tem_value_x = 0;
    max_tem_value_y = 0;
}

void Temperature::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);
    QPainter painter(this);
    for (int i=0;i<32;i++) {
        for (int j=0;j<32;j++) {
            //hua shua QColor(204,202ui->stopBtn->setFont(TextFont);,202,80) // 参数呢，一、二、三设置颜色，第四个设置透明
            painter.setBrush(QColor(rgba[i*32+j][0],rgba[i*32+j][1],rgba[i*32+j][2],rgba[i*32+j][3]));
            painter.setPen(QColor(rgba[i*32+j][0],rgba[i*32+j][1],rgba[i*32+j][2],rgba[i*32+j][3]));//hua bi
            painter.save();
            painter.drawRect(j*PIX_SIZE,i*PIX_SIZE,PIX_SIZE,PIX_SIZE);//j for width, i for height
            painter.restore();
        }
    }

    painter.setPen(QPen(Qt::red, 4));
    painter.setBrush(QColor(255, 255, 255, 0));
    painter.save();

    painter.drawRect(rect_x1*PIX_SIZE,rect_y1*PIX_SIZE,(rect_x2-rect_x1)*PIX_SIZE,(rect_y2-rect_y1)*PIX_SIZE);
    painter.restore();

    painter.setPen(QPen(Qt::black, 4));
    painter.setBrush(QColor(0, 0, 0, 255));
    painter.save();
    painter.drawRect(max_tem_value_x*PIX_SIZE, max_tem_value_y*PIX_SIZE, PIX_SIZE, PIX_SIZE);//x from TemModule for width, y from TemModule for height
    painter.restore();
}

void Temperature::resizeEvent(QResizeEvent *)
{ 
}

void Temperature::StartTemperature()
{
    if(this->isHidden())
    {
        this->show();
    }
    TemUpdateSlot();

    if(!timer->isActive())
    {
        timer->start(HIDE_TIME);
    }
}

void Temperature::TemUpdateSlot()
{ 
    GetTotalTemValue();
    Rect(0, 0, 1, 1);
    GetRGBAValue(rgba);
    this->update();
}

void Temperature::TemUpdate(const int x0,const int y0,const int x1,const int y1)
{
    if(this->isHidden())
    {
        this->show();
    }
    static double env_tem_value = ENV_THRESHOLD;

    GetTotalTemValue();

    if(env_tem_value >= ENV_THRESHOLD)
    {
        int offset_x =  (x1 - x0)/5;
        int offset_y =  (y1 - y0)/5;

        rect_x1 = x0 + offset_x;
        rect_y1 = y0 + offset_y;
        rect_x2 = x1 - offset_x;
        rect_y2 = y1 - offset_y;
    }else{
        rect_x1 = x0;
        rect_y1 = y0;
        rect_x2 = x1;
        rect_y2 = y1;
    }
    Rect(rect_x1, rect_y1, rect_x2, rect_y2);

    TemperatureInfo tem_perature_info_s;
    tem_perature_info_s.body_tem_value = GetBodyTemValue();
    tem_perature_info_s.env_tem_value = GetEnvTemValue();
    tem_perature_info_s.amt_tem_value = GetAmtTemValue();
    tem_perature_info_s.aver_tem_value = GetAverTemValue();
    tem_perature_info_s.max_value = GetMaxValue();
    max_tem_value_x = GetMaxValueCoord_X();
    max_tem_value_y = GetMaxValueCoord_Y();
    env_tem_value = tem_perature_info_s.env_tem_value;

    GetRGBAValue(rgba);

    QVariant DataVar;
	DataVar.setValue(tem_perature_info_s);
    emit TemValueSign(DataVar);
    this->update();
}

void Temperature::StopTemperature()
{
    if(timer->isActive())
    {
        timer->stop();
    }
    this->hide();
}
