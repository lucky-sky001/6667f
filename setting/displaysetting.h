#ifndef DISPLAYSETTING_H
#define DISPLAYSETTING_H

#include <QWidget>
#include <QMouseEvent>
#include "ui_display.h"
#include <QProcess>
#include "setthingspart/systemset/setthingspart.h"

namespace Ui {
class Display;
}

class Display : public QWidget
{
    Q_OBJECT
    
public:    
    int brightness;
    int volume_value;
    int brightness_value;
    int led_brightness;
    bool voice_switch;

    QProcess *process_volume;


public:
    explicit Display(QWidget *parent = nullptr);
    ~Display();

    void setVolume(int);
    void setBrightness(int);
    void setLedBrightness(int);
    bool GetVoiceSwitch();

public slots:    
    void ChangeIsVoiceSlot(const bool checked);

protected slots:
    void SlotClickBack();


signals:
    void signal_back_display();
    void SigLedValueChanged(const int value);
    void VoiceBtChangedSign(const bool checked);
    //add by zhonglx start on 22th June
    void VoiceBtChangeDevSign(const int value);
    //add by zhonglx end on 22th June

private slots:
    void SlotSliderChanged_brightness(int value);
    void SlotSliderChanged_voice(int value);
    void SlotSliderChanged_led(int value);

    void SlotSliderRelease_brightness();
    void SlotSliderRelease_voice();
    void SlotSliderRelease_led();

    void VoiceBtChangedSlot(const bool checked);

private:
    Ui::Display *ui;
    bool initFromDB();
    unsigned char valueSysToUi(unsigned char val);
    unsigned char valueUiToSys(unsigned char val);

};

#endif
