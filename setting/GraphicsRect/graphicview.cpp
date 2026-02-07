#include "graphicview.h"
#include <QDebug>
#include <QDesktopWidget>
#include <QApplication> 

GraphicsView::GraphicsView(QWidget *parent) :
    QGraphicsView(parent)
{
    setStyleSheet("background: transparent;padding: 0px; border: 0px;");
    setAttribute(Qt::WA_StyledBackground,true);
    setWindowFlags(Qt::FramelessWindowHint);

    QDesktopWidget* desktopWidget = QApplication::desktop();
    QRect screenRect = desktopWidget->screenGeometry();             //获取设备屏幕大小

    setGeometry(0,0,screenRect.width(),screenRect.height());
    setAlignment(Qt::AlignTop|Qt::AlignLeft);

    tem = new Temperature(this);        //显示测温
    tem->setGeometry(0,0,32*PIX_SIZE,32*PIX_SIZE);
    tem_service = "";
    tem_fireware = tem->Get_Temfireware_Version();
    if(tem_fireware)
    {
        is_tem = true;
        char* ac = tem->getServiceVersion();
        QString srt(ac);
        tem_service = srt;
    }else{
        is_tem = false;
    }
    tem->Tem_closeDevice();

    scene = new GraphicsScene(this);
    this->setScene(scene);

    return_bt = new QPushButton(this);
    connect(return_bt, SIGNAL(clicked()), this, SLOT(ReturnBtSlot()));
    return_bt->setText("取消");
    return_bt->setGeometry(100,screenRect.height()-200,120,80);
    return_bt->setStyleSheet("background:#0080FF;color:white;font:25px");
    //scene->addWidget(return_bt);

    default_bt = new QPushButton(this);
    connect(default_bt, SIGNAL(clicked()), this, SLOT(DefaultBtSlot()));
    default_bt->setText("恢复默认");
    default_bt->setGeometry(screenRect.width()/2-60,screenRect.height()-200,120,80);
    default_bt->setStyleSheet("background:#0080FF;color:white;font:25px");

    save_bt = new QPushButton(this);
    connect(save_bt, SIGNAL(clicked()), this, SLOT(SaveBtSlot()));
    save_bt->setText("保存退出");
    save_bt->setGeometry(screenRect.width()-220,screenRect.height()-200,120,80);
    save_bt->setStyleSheet("background:#0080FF;color:white;font:25px");
    //scene->addWidget(save_bt);

    this->hide();
}

GraphicsView::~GraphicsView()
{
    StopTemperature();   
}

void GraphicsView::ReturnBtSlot()
{
    StopTemperature();
    emit signal_back();
    this->hide();
}

void GraphicsView::DefaultBtSlot()
{
    if(scene->m_RectItem){
        scene->m_RectItem->SetRectPosition(RIO_RANGE_X,RIO_RANGE_Y,RIO_RANGE_WIDTH,RIO_RANGE_WIDTH);
    }
}

void GraphicsView::SaveBtSlot()
{
    if(scene->m_RectItem){
       QRect rect = scene->m_RectItem->rect().toRect();
       emit TemperatureRioSignal(rect.topLeft().x(),rect.topLeft().y(),rect.width(),rect.height());
       qDebug() << "Selet Temperature rio rect : " << rect.topLeft().x()<<rect.topLeft().y()<<rect.width()<<rect.height();
    //    printf("rio rect :x = %d, y = %d,  w = %d, h = %d\n",rect.topLeft().x(),rect.topLeft().y(),rect.width(),rect.height());
   }
    StopTemperature();
    emit signal_back();
    this->hide();
}

void GraphicsView::StartTemperature()
{
    if(is_tem)
    {
        tem->Tem_openDevice();
        tem->StartTemperature();
    }
}

void GraphicsView::StopTemperature()
{
    if(is_tem)
    {
        tem->StopTemperature();
        tem->Tem_closeDevice();
    }
}