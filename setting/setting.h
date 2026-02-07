#ifndef SETTING_H
#define SETTING_H

#include <QWidget>
#include "about.h"
#include "network.h"
#include "faceparam.h"
#include "displaysetting.h"
#include "temmesure.h"
#include "qtkeyboard.h"
#include "settingsqlite.h"
#include "nfcandopendoor.h"
#include "passingcondition.h"
#include "relaymanage.h"
#include "wgmanage.h"
#include "rs485manage.h"
#include "admindebug.h"


namespace Ui {
class Setting;
}

class Setting : public QWidget
{
    Q_OBJECT

public:
    explicit Setting(QWidget *parent = nullptr);
    ~Setting();

    static SettingSqlite *Sql_Get() {
        static SettingSqlite sql;
        return &sql;
    }
    bool IsHide();

    About *ui_about;
    Network *ui_network;
    FaceParam *ui_faceparam;
    Display *ui_display;
    TemMesure *ui_temmesure;
    NFCandOpenDoor *ui_nfcandopendoor;
    PassingCondition *ui_passingcondition;
    RelayManage *ui_relayManage;
    WgManage *ui_wgManage;
    Rs485Manage *ui_rs485Manage;
    AdminDebug *ui_admindebug;


protected:
    void resizeEvent(QResizeEvent *);

protected slots:
    void SlotClickAbout();
    void SlotClickNetwork();
    void SlotClickFaceParam();
    void SlotClickDisplaySetting();
    void SlotClickTemMesure();
    void SlotClickNFCandOpenDoor();
    void SlotClickpassingcondition();
    void SlotClickwgManage();
    void SlotClickrs485Manage();
    void SlotClickrelayManage();
    void SlotClickadmindebugManage();
    void SlotClickExit();

    void subPage_back_about();
    void subPage_back_network();
    void subPage_back_face();
    void subPage_back_display();
    void subPage_back_temmesure();
    void subPage_back_nfcandopendoor();
    void subPage_back_passingcondition();
    void subPage_back_relayManage();
    void subPage_back_wgManage();
    void subPage_back_rs485Manage();
    void subPage_back_admindebugManage();

signals:
    void back_clicked();
    void ReturnMainViewSign();

private:
    void TempVersion(const int version);
    void TempServiceVersion(const QString version);

    Ui::Setting *ui;
    S_QKeyBoard *keyboard;
};


#endif // SETTING_H
