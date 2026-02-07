#ifndef NFCANDOPENDOOR_H
#define NFCANDOPENDOOR_H

#include <QWidget>
#include <QJsonArray> 
#include <QJsonDocument> 
#include <QJsonObject>


#define FILE_PATH_time_Setting "/userdata/Log/reboottime.txt"        //文件路径

namespace Ui {
class NFCandOpenDoor;
}

class NFCandOpenDoor : public QWidget
{
    Q_OBJECT

public:
    explicit NFCandOpenDoor(QWidget *parent = 0);
    ~NFCandOpenDoor();
    void clearLineEdit();
    


public slots:
    void ReadSimCard(QJsonDocument doc);  // 读取卡号

signals:
    void signal_back_nfcandopendoor();


private slots:


    void SlotClickBack();
    void checkoutSanSlot();
    void checkoutErSlot();
    void checkoutNfcSlot();


private:
    Ui::NFCandOpenDoor *ui;
    QString nfcconfsetting = "sanheyi";
};



#endif // NFCANDOPENDOOR_H
