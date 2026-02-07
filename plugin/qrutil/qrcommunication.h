//
// Created by zhonglx on 2022/7/11.
//

#ifndef QRCOMMUNICATION_H
#define QRCOMMUNICATION_H


class AbstractQR : public QObject{
public:

};


//抽象平台工厂
class AbstractQRFactory : public QObject{
public:
    virtual AbstractQR* CreateRealproduct(QObject *parent,int qrinterval) = 0;
};


#endif //QRCOMMUNICATION_H
