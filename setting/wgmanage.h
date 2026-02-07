/************************************************************************
 * 文件名称：wgmanage.h wgmanage.cpp wgmanage.ui
 * 依赖  库：libwiegand.so
 * 模块功能：韦根的收发与显示功能
 * **********************************************************************/
#ifndef WGMANAGE_H
#define WGMANAGE_H

#include <QWidget>
#include "wiegand.h"
#include "qtkeyboard.h"

namespace Ui {
class WgManage;
}

class WgManage : public QWidget
{
    Q_OBJECT

public:
    explicit WgManage(QWidget *parent = nullptr);
    ~WgManage();
    void StartShow();

protected:
    void paintEvent(QPaintEvent *);
    void resizeEvent(QResizeEvent *);

signals:
    void signal_back();

private slots:
    void on_btn_back_clicked();
    void on_bt_wg26_clicked();
    void on_bt_wg34_clicked();
    void ReadWdResultSlot(QString reslut);

private:
    Ui::WgManage *ui;
    S_QKeyBoard *keyboard;
    Wiegand wiegand;
    bool is_open_wg26;
    bool is_open_wg34;
};

#endif // WGMANAGE_H
