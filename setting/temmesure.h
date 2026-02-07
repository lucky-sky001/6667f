#ifndef TEMMESURE_H
#define TEMMESURE_H

#include <QWidget>
#include "GraphicsRect/graphicview.h"

namespace Ui {
class TemMesure;
}

class TemMesure : public QWidget
{
    Q_OBJECT

public:
    explicit TemMesure(QWidget *parent = nullptr);
    ~TemMesure();
    GraphicsView *graphics;  
    int xpos,xlength,ypos,ylength;
    bool is_open;
    bool is_info;
    bool is_abnormity;
    float max_temperature;
    float min_temperature;
    int temp_voice;
//add by zhonglx start on 22th June
public slots:
     void UpdateDectTemperature(const QString, const int);
     void UpdateMaxMinTemperature(const QString, const float);
     void InitTemperature();
//add by zhonglx end on 22th June
private:
    Ui::TemMesure *ui;
    void initFromDB();

protected slots:
    void SlotClickBack();
    void SlotClickPosSetting();
    void SlotClickTemswitch(const bool);
    void SlotClickabnormityswitch(const bool);
    void SlotClickInfoswitch(const bool);
    void GraphicsViewBack();
    void SlotSettingFinished(const int,const int,const int,const int);

private slots:
    void SlotSliderChanged_voice(int value);
    void SlotSliderRelease_voice();

signals:
    void signal_back_temmesure();
    //add by zhonglx start on 22th June
    void VoiceBtChangedTemSign(const int value);
    //add by zhonglx end on 22th June
};

#endif // TEMMESURE_H
