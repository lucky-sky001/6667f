#include "temmesure.h"
#include "ui_temmesure.h"
#include "setting.h"

TemMesure::TemMesure(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::TemMesure)
{
    ui->setupUi(this);
    setStyleSheet("padding: 0px; border: 0px;");
    setAttribute(Qt::WA_StyledBackground,true);
    setWindowFlags(Qt::FramelessWindowHint);

    this->hide();




    setStyleSheet("background: white");
    connect(ui->btn_back, SIGNAL(clicked()),this,SLOT(SlotClickBack()));

    connect(ui->btn_pos_setting, SIGNAL(clicked()),this,SLOT(SlotClickPosSetting()));
    connect(ui->tem_switch, SIGNAL(checkedChanged(const bool)),this,SLOT(SlotClickTemswitch(const bool)));
    connect(ui->info_switch, SIGNAL(checkedChanged(const bool)),this,SLOT(SlotClickInfoswitch(const bool)));
    connect(ui->abnormity_switch, SIGNAL(checkedChanged(const bool)),this,SLOT(SlotClickabnormityswitch(const bool)));

    graphics = new GraphicsView();
    connect(graphics, SIGNAL(signal_back()),this,SLOT(GraphicsViewBack()));
    connect(graphics, SIGNAL(TemperatureRioSignal(const int,const int,const int,const int)),this,SLOT(SlotSettingFinished(const int,const int,const int,const int)));
    graphics->scene->creatRect(xpos,ypos,xlength,ylength);

    ui->info_switch->setChecked(false);
    is_info = false;

    connect(ui->slider_voice_temp, SIGNAL(valueChanged(int)), this, SLOT(SlotSliderChanged_voice(int)));

    connect(ui->slider_voice_temp, SIGNAL(sliderReleased()), this, SLOT(SlotSliderRelease_voice()));


    initFromDB();
}

TemMesure::~TemMesure()
{
    if(graphics)
    {
        delete graphics;
    }
    delete ui;
}

void TemMesure::initFromDB()
{
    SettingSqlite *sql = Setting::Sql_Get();
    xpos = sql->getDBDataForTemMesureXpos();
    if(xpos < 0){       //数据库不存在，新建数据库
        sql->insertDBDataForTemMesure(true,RIO_RANGE_X,RIO_RANGE_WIDTH,RIO_RANGE_Y,RIO_RANGE_WIDTH,false,37.3,35.0,100);
    }
    is_open = sql->getDBDataForTemMesureSwitch();
    xpos = sql->getDBDataForTemMesureXpos();
    xlength = sql->getDBDataForTemMesureXlength();
    ypos = sql->getDBDataForTemMesureYpos();
    ylength = sql->getDBDataForTemMesureYlength();
    is_abnormity = sql->getDBDataForabnormitySwitch();
    max_temperature = sql->getDBDataForMaxTemperature();
    min_temperature = sql->getDBDataForMinTemperature();
    temp_voice = sql->getDBDataForTemVoice();
    //设置测温开关
    ui->tem_switch->setChecked(is_open);
    ui->btn_pos_setting->setVisible(is_open);
    ui->abnormity_switch->setChecked(is_abnormity);
    ui->slider_voice_temp->setValue(temp_voice);
    ui->label_voice->setText(QString::number(temp_voice));


    ui->abnormity_switch->setHidden(1);
    ui->label_7->setHidden(1);

}

void TemMesure::GraphicsViewBack()
{
    this->show();
}

void TemMesure::SlotClickBack()
{
    max_temperature = 42.0;
    min_temperature = 35.5;

    Setting::Sql_Get()->insertDBDataForTemMesure(ui->tem_switch->getChecked(), xpos, xlength, ypos, ylength,ui->abnormity_switch->getChecked(),max_temperature,min_temperature,ui->slider_voice_temp->value());
    this->hide();
    emit signal_back_temmesure();
    emit VoiceBtChangedTemSign(ui->slider_voice_temp->value());
}

void TemMesure::SlotClickPosSetting()
{
    this->hide();
    initFromDB();
    graphics->scene->m_RectItem->SetRectPosition(xpos,ypos,xlength,ylength);
    graphics->show(); 
    graphics->StartTemperature();
    ui->tem_switch->setChecked(is_open);
    ui->btn_pos_setting->setVisible(is_open);
}

void TemMesure::SlotSettingFinished(const int x,const int y,const int w,const int h)
{
    if(x >= 0 && y >= 0 && w >= 0 && h >= 0){
        xpos = x;
        xlength = w;
        ypos = y;
        ylength = h;
        Setting::Sql_Get()->insertDBDataForTemMesure(ui->tem_switch->getChecked(), xpos, xlength, ypos, ylength,ui->abnormity_switch->getChecked(),max_temperature,min_temperature,ui->slider_voice_temp->value());
    }
}

void TemMesure::SlotSliderChanged_voice(int value)
{
    ui->label_voice->setText(QString::number(value));
}

void TemMesure::SlotSliderRelease_voice()
{

}

void TemMesure::SlotClickTemswitch(const bool val)
{
    ui->btn_pos_setting->setVisible(val);
    Setting::Sql_Get()->insertDBDataForTemMesure(val, xpos, xlength, ypos, ylength,ui->abnormity_switch->getChecked(),max_temperature,min_temperature,ui->slider_voice_temp->value());
    is_open = val;
}

void TemMesure::SlotClickabnormityswitch(const bool val)
{
    Setting::Sql_Get()->insertDBDataForTemMesure(ui->tem_switch->getChecked(), xpos, xlength, ypos, ylength,val,max_temperature,min_temperature,ui->slider_voice_temp->value());
    is_abnormity = val;
}

void TemMesure::SlotClickInfoswitch(const bool val)
{
    is_info = val;
}
//add by zhonglx start on 22th June
void TemMesure::UpdateDectTemperature(const QString obj, const int val)
{
    Setting::Sql_Get()->insertDBDataForTemMesureParam(obj, val);
}

void TemMesure::UpdateMaxMinTemperature(const QString obj, const float val)
{
    Setting::Sql_Get()->insertDBDataForTemMesureParam(obj, val);
}

void TemMesure::InitTemperature()
{
    SettingSqlite *sql = Setting::Sql_Get();
    xpos = sql->getDBDataForTemMesureXpos();
    if(xpos < 0){       //数据库不存在，新建数据库
        sql->insertDBDataForTemMesure(false,RIO_RANGE_X,RIO_RANGE_WIDTH,RIO_RANGE_Y,RIO_RANGE_WIDTH,false,37.3,35.0,100);
    }
    else
        sql->insertDBDataForTemMesure(false,xpos,xlength,ypos,ylength,false,max_temperature,min_temperature,temp_voice);

    is_open = sql->getDBDataForTemMesureSwitch();
    is_abnormity = sql->getDBDataForabnormitySwitch();
    qDebug()<<"InitTemperature----is_open=="<<is_open;



}
//add by zhonglx end on 22th June
