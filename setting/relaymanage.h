/************************************************************************
 * 文件名称：relaymanage.h relaymanage.cpp relaymanage.ui
 * 依赖  库：libnfc.so
 * 模块功能：nfc模块读取与显示功能
 * **********************************************************************/
#ifndef RELAYMANAGE_H
#define RELAYMANAGE_H

#include <QWidget>
#include "relay.h"

namespace Ui {
class RelayManage;
}

class RelayManage : public QWidget
{
    Q_OBJECT

public:
    explicit RelayManage(QWidget *parent = nullptr);
    ~RelayManage();

protected:
    void paintEvent(QPaintEvent *);
    void resizeEvent(QResizeEvent *);

signals:
    void signal_back();

private slots:
    void on_btn_back_clicked();
    void on_bt_relay_clicked();
    void on_bt_relay_1_clicked();

private:
    Ui::RelayManage *ui;
    bool is_open_relay;
    bool is_open_relay1;
};

#endif // RELAYMANAGE_H
