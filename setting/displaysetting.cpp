#include "ui_display.h"
#include "displaysetting.h"
#include "setting.h"
// #include "adplayer/XFFmpeg.h"

#include <iostream>
#include <cstdlib>
#include <QFile>
#include <QMessageBox>
#include <QPainter>
#include <QSlider>
#include <QStyleOption>
#include <QDebug>
#include <unistd.h> 

Display::Display(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::Display)
{
    ui->setupUi(this);
    setAttribute(Qt::WA_StyledBackground,true);
    this->hide();
    ui->slider_brightness->setMinimum(1);
    setStyleSheet("background: white");

    this->connect(ui->btn_back, SIGNAL(clicked()),this,SLOT(SlotClickBack()));
    connect(ui->slider_voice, SIGNAL(valueChanged(int)), this, SLOT(SlotSliderChanged_voice(int)));
    connect(ui->slider_brightness, SIGNAL(valueChanged(int)), this, SLOT(SlotSliderChanged_brightness(int)));
    connect(ui->slider_ledBrightness,SIGNAL(valueChanged(int)), this, SLOT(SlotSliderChanged_led(int)));

    connect(ui->slider_voice, SIGNAL(sliderReleased()), this, SLOT(SlotSliderRelease_voice()));
    connect(ui->slider_brightness, SIGNAL(sliderReleased()), this, SLOT(SlotSliderRelease_brightness()));
    connect(ui->slider_ledBrightness,SIGNAL(sliderReleased()), this, SLOT(SlotSliderRelease_led()));

    connect(ui->sw_widget, SIGNAL(checkedChanged(const bool)), this, SLOT(VoiceBtChangedSlot(const bool)));


    if(!initFromDB())
    {
        //亮度
        brightness = Setthingspart::getInstance().getBrightness();
        ui->slider_brightness->setValue(valueSysToUi(brightness));

        //补光灯
        led_brightness = Setthingspart::getInstance().getLedBrightness();
        ui->slider_ledBrightness->setValue(valueSysToUi(led_brightness));

        //音量
        int vol = Setthingspart::getInstance().getVolume();
        ui->slider_voice->setValue(vol);

        //Check current sound & brightness's value
    }
}

Display::~Display()
{
    delete ui;
}

bool Display::initFromDB()
{
    //亮度
    SettingSqlite *sql = Setting::Sql_Get();
    int bright = sql->getDBDataForSystemSetting(1);      //亮度
    int led = sql->getDBDataForSystemSetting(2);         //补光灯
    int volume = sql->getDBDataForSystemSetting(3);      //音量
    voice_switch = sql->getDBDataForVoiceSwitch();       //语音
    if(bright >= 0)
    {
        setBrightness(bright);
    }
    if(led >= 0)
        setLedBrightness(led);
    if(volume >= 0)  {
        setVolume(volume);

        ui->sw_widget->setChecked(voice_switch);
        emit VoiceBtChangedSign(voice_switch);
    }
    else {
        return false;
    }
    return true;
}

unsigned char Display::valueSysToUi(unsigned char val)
{
    return (unsigned char)(val * 0.3921 + 0.5);
}

unsigned char Display::valueUiToSys(unsigned char val)
{
    return (unsigned char)(val * 2.55 + 0.5);
}

void Display::SlotClickBack()
{
    SettingSqlite *sql = Setting::Sql_Get();
    sql->insertDBDataForSystemSetting(ui->slider_brightness->value(), ui->slider_ledBrightness->value(), ui->slider_voice->value(), ui->sw_widget->getChecked());
    this->hide();
    setVolume(ui->slider_voice->value());
    setBrightness(ui->slider_brightness->value());
    setLedBrightness(ui->slider_ledBrightness->value());
    emit signal_back_display();

    emit VoiceBtChangeDevSign(ui->slider_voice->value());

}



void Display::setVolume(int value)      //0 - 100
{
    Setthingspart::getInstance().setVolume(value);                    //设置音量  0-100
    ui->slider_voice->setValue(value);
    ui->label_voice->setText(QString::number(value));
}

void Display::setBrightness(int value)      //0 - 100
{
    Setthingspart::getInstance().setBrightness(value);                //亮度      0-100
    ui->slider_brightness->setValue(value);
    ui->label_brightness->setText(QString::number(value));
}

void Display::setLedBrightness(int value)
{
    ui->label_ledBrightness->setText(QString::number(value));
    ui->slider_ledBrightness->setValue(value);
    emit SigLedValueChanged(value);
}

/* Value change slots */
void Display::SlotSliderChanged_brightness(int value)
{
    ui->label_brightness->setText(QString::number(value));
}

void Display::SlotSliderChanged_led(int value)
{
    ui->label_ledBrightness->setText(QString::number(value));
}
void Display::SlotSliderChanged_voice(int value)
{
    ui->label_voice->setText(QString::number(value));
}

/* Release Slots */

void Display::SlotSliderRelease_voice()
{
    int value = ui->slider_voice->value();
    Setthingspart::getInstance().setVolume(value);
}

void Display::SlotSliderRelease_led()
{
    int value = ui->slider_ledBrightness->value();
    Setthingspart::getInstance().setLedBrightness(value);                //亮度      0-100
    emit SigLedValueChanged(value);
}

void Display::SlotSliderRelease_brightness()
{
    int value = ui->slider_brightness->value();
    Setthingspart::getInstance().setBrightness(value);                //亮度      0-100
}

/* Buttons */
void Display::VoiceBtChangedSlot(const bool checked)
{
    voice_switch = checked;
    emit VoiceBtChangedSign(checked);
}

bool Display::GetVoiceSwitch()
{
    return voice_switch;
}

void Display::ChangeIsVoiceSlot(const bool checked)
{
    voice_switch = checked;
    ui->sw_widget->setChecked(checked);
    SettingSqlite *sql = Setting::Sql_Get();
    sql->insertDBDataForSystemSetting(ui->slider_brightness->value(), ui->slider_ledBrightness->value(), ui->slider_voice->value(), ui->sw_widget->getChecked());
}
