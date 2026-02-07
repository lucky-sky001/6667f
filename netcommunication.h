//
// Created by zhonglx210311 on 2022/3/11.
//

#ifndef CDWLWSMARTACCESSCONTROL_NETCOMMUNICATION_H
#define CDWLWSMARTACCESSCONTROL_NETCOMMUNICATION_H


class Abstractnetwork : public QObject{
public:

};


//抽象平台工厂
class AbstractFactory : public QObject{
public:
    virtual Abstractnetwork* CreateRealproduct() = 0;
};


#endif //CDWLWSMARTACCESSCONTROL_NETCOMMUNICATION_H
