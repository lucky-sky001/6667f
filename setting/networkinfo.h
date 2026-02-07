#ifndef NETWORKINFO_H
#define NETWORKINFO_H

#include <QWidget>
#include "qtkeyboard.h"
#include "ui_networkinfo.h"
#include <QTimer>

class NetworkInfo : public QWidget
{
    Q_OBJECT
    bool editSetSlots(QString &address, QString &netmask, QString &gateway, QString &dns1, QString &dns2);
    void initUIInfo();
    int setType;

public:
    explicit NetworkInfo(QWidget *parent = nullptr);
    ~NetworkInfo();

    bool checkAddress(QString &address);

    void setInfoType(int type);         //1:4g   2:wifi   3:ethernet
    void setupInfoFrom_dbserver(QString netType);    //"wlan0" , "eth0" , "ppp0"

protected:
    void showEvent(QShowEvent *);
    void hideEvent(QHideEvent *);

private slots:
    void SlotClickBack();
    void SlotClickSave();
    void SlotInfoMethodChanged(const QString &cur_text);
    void SlotTimeout();

signals:
    void signal_back();
    void signal_saved();

private:
    Ui::NetworkInfo *ui;
    QTimer timer;
    bool initFromDB();
    

    S_QKeyBoard *keyboard;
};

#endif

