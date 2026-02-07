//
// Created by zhonglx210524 on 2022/5/24.
//

#ifndef VOICECOMMUNICATION_H
#define VOICECOMMUNICATION_H


class Abstractvoice : public QObject{
public:
    // virtual void run() = 0;
    virtual bool GetRingtoneStatus() = 0;

public slots:
    virtual void SetIsVoiceSlot(const bool index) = 0;
};


//抽象平台工厂
class AbstractvoiceFactory : public QObject{
public:
    virtual Abstractvoice* CreateRealproduct() = 0;
};


#endif //VOICECOMMUNICATION_H
