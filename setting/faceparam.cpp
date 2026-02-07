#include "ui_faceparam.h"
#include "faceparam.h"
#include "setting.h"

#include <iostream>
#include <QPainter>
#include <QStyleOption>
#include <QSlider>
#include <QDebug>
#include <QDir>
#include <QDebug>
#include <QMessageBox>
#include "messagebox.h"

FaceParam::FaceParam(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::FaceParam)
{
    ui->setupUi(this);
    setAttribute(Qt::WA_StyledBackground,true);
    this->hide();

    this->connect(ui->btn_back, SIGNAL(clicked()),this,SLOT(SlotClickBack()));

    connect(ui->slider_face, SIGNAL(valueChanged(int)), this, SLOT(SlotSliderChanged_face(int)));
    connect(ui->slider_faceSize, SIGNAL(valueChanged(int)), this, SLOT(SlotSliderChanged_faceSize(int)));
    connect(ui->liveness_btn, SIGNAL(checkedChanged(const bool)), this, SLOT( ChangedLivenessSlot(const bool)));

    connect(ui->btn_loadface, SIGNAL(clicked()), this, SLOT( LoadFaceSlot()));
    connect(ui->btn_clearface, SIGNAL(clicked()), this, SLOT( ClearFaceSlot()));
    connect(ui->btn_hr, SIGNAL(clicked()), this, SLOT( checkoutHRSlot()));
    connect(ui->btn_mv, SIGNAL(clicked()), this, SLOT( checkoutMVSlot()));
    ui->btn_loadface->hide();
    ui->btn_clearface->hide();
    ui->btn_hr->hide();
    ui->btn_mv->hide();
    ui->label_9->hide();
    ui->label_face->setText(QString::number(ui->slider_face->value()));
    ui->label_faceSize->setText(QString::number(ui->slider_faceSize->value()));
	
    initFromDB();


}

FaceParam::~FaceParam()
{
    delete ui;
}

bool FaceParam::initFromDB()
{
    SettingSqlite *sql = Setting::Sql_Get();

    int FaceRatio = sql->getDBDataForFaceRatio();
    int FaceThreshold = sql->getDBDataForFaceThreshold();
    int LiveSwitch = sql->getDBDataForLivingDetect();
    bool direction = sql->getDBDataForPassDirection();

    //以下部分调用会改变数据库的值
    SetFaceSize(FaceRatio);      //人脸占比
    SetFace(FaceThreshold);      //人脸阈值
    SetLiveSwitch(LiveSwitch);   //活体检测开关

    if(direction)
    {
        SetTrafficSlot("进");        //通行方向   true:进     false:出
    }
    else
        SetTrafficSlot("出");
    return true;
}

void FaceParam::saveAll()
{
    SettingSqlite *sql = Setting::Sql_Get();
    bool direction = false;
    sql->insertDBDataForFaceParams(ui->slider_faceSize->value(), ui->slider_face->value(), ui->liveness_btn->getChecked(), direction);
}

void FaceParam::SlotClickBack()
{
    saveAll();

    this->hide();
    emit signal_back_face();

}

void FaceParam::SetFaceSize(int index)
{
    ui->slider_faceSize->setValue(index);
    ui->label_faceSize->setText(QString::number(index));
    saveAll();
}

void FaceParam::SetFace(int index)
{
    ui->slider_face->setValue(index);
    ui->label_face->setText(QString::number(index));
    saveAll();
}

void FaceParam::SetLiveSwitch(bool live)
{
    
    ui->liveness_btn->setChecked(live);
    saveAll();
}

void FaceParam::SlotSliderChanged_face(int value)
{
    ui->label_face->setText(QString::number(value));
    emit FaceCmpParamSign(value);
}

void FaceParam::SlotSliderChanged_faceSize(int value)
{
    ui->label_faceSize->setText(QString::number(value));
    emit FaceRatioSign(value);
}


void FaceParam::SetTraffic(const int passDirection)
{
    switch (passDirection) {
    case 0:
    case 1:
        SetTrafficSlot("进");
        break;
    case 2:
        SetTrafficSlot("出");
        break;
    default:
        break;
    }
}

void FaceParam::SetTrafficSlot(const QString item)
{
    saveAll();
}

void FaceParam::SetSavedFaces(int num)
{
   ui->label_saved_num->setText(QString::number(num));
}

void FaceParam::resizeEvent(QResizeEvent *)
{
}

bool FaceParam::GetLivnessStatus()
{
    return ui->liveness_btn->getChecked();
}

void FaceParam::ChangedLivenessSlot(const bool checked)
{
    emit LivenessChangeSign(checked);
}

void FaceParam::LoadFaceSlot()
{
    printf("[ %s %d ]------------- ---------- \n",__func__,__LINE__);
    
    QDir dir("/userdata/Image/face");
    if(!dir.exists())
    {
        QMessageBox::critical(this,tr("错误"),tr("文件夹找不到"));
        return;
    }
    dir.setFilter(QDir::NoDotAndDotDot|QDir::AllEntries);
    dir.setSorting(QDir::Time | QDir::DirsFirst);
    QFileInfoList list = dir.entryInfoList();
    printf("[ %s %d ]------------- ---------- \n",__func__,__LINE__);
    // if(list.size() > 0)
    //     emit mqttClearFeatureRAMSign();
    for(int i=0;i<list.size();i++)
    {
        if(list.at(i).isFile())
        {
            if(list.at(i).suffix() == "jpg" || list.at(i).suffix() == "png" || list.at(i).suffix() == "bmp")
            {
                QString savePath("/userdata/Image/face/");
                savePath = savePath + list.at(i).fileName();
                emit AddNewFacePhotoForVisitor(savePath);
                usleep(100*1000);
                printf("[ %s %d ]------------- file name:%s---------- \n",__func__,__LINE__,savePath.toStdString().data());
            }
        }
    }
    if(list.size() > 0)
    {
        MessageBox msg;
        msg.setWindowTitle("人脸提取");
        msg.setText("照片推送完成");
        msg.addButton("确定",QMessageBox::YesRole);
        int result = msg.exec();
    }

}

void FaceParam::ClearFaceSlot()
{
    emit mqttClearFeatureRAMSign();
}

void FaceParam::checkoutHRSlot()
{
    MessageBox msg;
    QProcess *process = new QProcess();
    
    msg.setWindowTitle("切换算法");
    msg.setText("确定切换虹软算法?");
    msg.addButton("确定",QMessageBox::YesRole);
    msg.addButton("取消",QMessageBox::NoRole);
    int result = msg.exec();
    switch(result)
    {
        case 0:
            system("rm /userdata/Image/feature/masterTable.db");
            system("cp /etc/profile.d/RkEnv.hr /etc/profile.d/RkEnv.h");
            system("cp /userdata/app/com.telpo.face/faceapp_hr /userdata/app/com.telpo.face/faceapp_bak");
            system("rm /userdata/app/com.telpo.face/faceapp");
            system("reboot -f");
            // char cmd[100];
            // strcpy(cmd,"killall -9 faceapp");
            // system(cmd);

            // process->setProgram("cp /userdata/app/com.telpo.face/faceapp_hr /userdata/app/com.telpo.face/faceapp_bak");
            // process->start();
            // process->waitForFinished(5000);
            // process->kill();
            // process->close();
            // delete process;

            break;
        case 1:

            break;
        default: break;
    }
}

void FaceParam::checkoutMVSlot()
{
    MessageBox msg;
    QProcess *process = new QProcess();
    
    msg.setWindowTitle("切换算法");
    msg.setText("确定切换小视算法?");
    msg.addButton("确定",QMessageBox::YesRole);
    msg.addButton("取消",QMessageBox::NoRole);
    int result = msg.exec();
    switch(result)
    {
        case 0:
            system("rm /userdata/Image/feature/masterTable.db");
            system("cp /etc/profile.d/RkEnv.mv /etc/profile.d/RkEnv.h");
            system("cp /userdata/app/com.telpo.face/faceapp_mv /userdata/app/com.telpo.face/faceapp_bak");
            system("rm /userdata/app/com.telpo.face/faceapp");
            system("reboot -f");
            // char cmd[100];
            // strcpy(cmd,"killall -9 faceapp");
            // system(cmd);
            // process->setProgram("cp /userdata/app/com.telpo.face/faceapp_mv /userdata/app/com.telpo.face/faceapp_bak");
            // process->start();
            // process->waitForFinished(5000);
            // process->kill();
            // process->close();
            // delete process;

            
            break;
        case 1:

            break;
        default: break;
    }
}
