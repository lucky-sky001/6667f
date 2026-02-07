#include "passingcondition.h"
#include "ui_passingcondition.h"
#include "setting.h"
#include "messagebox.h"
#include<unistd.h>


#define ITUDE_FILE_PATH "/userdata/app/com.telpo.face/longlatitude.txt"        //文件路径

PassingCondition::PassingCondition(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::PassingCondition)
{
    ui->setupUi(this);
    setAttribute(Qt::WA_StyledBackground,true);
    setWindowFlags(Qt::FramelessWindowHint);
    this->hide();
    setStyleSheet("background: white");

    ui->label_4->setText("");
    ui->label_5->setText("");
    ui->label_ICCID->setText("");
    
    connect(ui->pushButton, SIGNAL(clicked()),this,SLOT(SlotupdateCLBS()));    

    QFile file(ITUDE_FILE_PATH);   
    if(file.exists())
    {
        file.open( QIODevice::ReadWrite | QIODevice::Text );
        int i = 0;
        QString longitude;
        QString latitude ;
        while(file.atEnd() == false)//文件没到末尾就执行循环体内容
		{
		    QByteArray buf = file.readLine();//读取一行的数据
		    qDebug()<<buf;
            if(i == 0)
            {
                QString str = buf;
                longitude = "经度:   "+str.replace("longitude:","");
            }
            else if(i == 1)
            {
                QString str = buf;
                latitude = "纬度:   " + str.replace("latitude:","");;
            }
            i++;
		}
        ui->label_2->setText(longitude);
        ui->label_3->setText(latitude);

        jingdu = longitude;
        weidu = latitude;
        
        file.close();
        // printf("[%s:%d]- --------- file is not exists\n",__func__,__LINE__);

    }
   

}

PassingCondition::~PassingCondition()
{
    delete ui;
}

void PassingCondition::on_btn_back_clicked()
{
    hide();
    emit signal_back_passingcondition();
}



void PassingCondition::SlotupdateCLBS()
{
    QString weidu1 = "";
    QString jingdu1 = "";
    int ret = Setthingspart::getInstance().getItude(weidu1,jingdu1);
    QString longitude = "经度:   "+jingdu1;
    QString latitude = "纬度:   "+weidu1;
    
    ui->label_2->setText(longitude);
    ui->label_3->setText(latitude);
    
    printf("[%s:%d]- ---------weidu: %s\n",__func__,__LINE__,weidu1.toStdString().data());
    printf("[%s:%d]- ---------jingdu: %s\n",__func__,__LINE__,jingdu1.toStdString().data());
    sleep(1);
    QString iccid = Setthingspart::getInstance().getICCID();
    printf("[%s:%d]- ---------iccid: %s\n",__func__,__LINE__,iccid.toStdString().data());
    ui->label_ICCID->setText(iccid);
    sleep(1);
    int count = Setthingspart::getInstance().getCSQ();
    printf("[%s:%d]- ---------count: %d\n",__func__,__LINE__,count);
    sleep(1);
    QString imei = Setthingspart::getInstance().getIMEI();
    printf("[%s:%d]- ---------imei: %s\n",__func__,__LINE__,imei.toStdString().data());
    ui->label_4->setText(QString::number(count));
    ui->label_5->setText(imei);

}
