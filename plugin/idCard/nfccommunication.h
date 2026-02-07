//
// Created by zhonglx on 2022/7/4.
//

#ifndef NFCCOMMUNICATION_H
#define NFCCOMMUNICATION_H


class AbstractNFC : public QObject{
public:
    virtual void SetStatus(const bool is_open) = 0;                     //设置是否开启二代证模块的读取
    virtual void clear() = 0;                                           //清空显示
    virtual void Setcardinterval(int cardinterval)=0;                 //设置读卡间隔
};


//抽象平台工厂
class AbstractNFCFactory : public QObject{
public:
    virtual AbstractNFC* CreatenfcRealproduct(int cardinterval) = 0;
};


#endif //NFCCOMMUNICATION_H
