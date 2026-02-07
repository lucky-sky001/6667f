/************************************************************************
 * 文件名称：rs485manage.h rs485manage.cpp rs485manage.ui
 * 依赖  库：librs485.so
 * 模块功能：rs485模块通信与显示功能
 * **********************************************************************/
#ifndef RS485MANAGE_H
#define RS485MANAGE_H

#include <QWidget>
#include <QList>
#include <QButtonGroup>
#include <QDebug>
#include "qtkeyboard.h"
#include "rs485.h"

namespace Ui {
class Rs485Manage;
}

class Rs485Manage : public QWidget
{
    Q_OBJECT
public:
    Rs485Manage(QWidget *parent = nullptr);
    ~Rs485Manage();
    int Rs485Init();

protected:
    void paintEvent(QPaintEvent *);
    void resizeEvent(QResizeEvent *);

signals:
    void signal_back();

private slots:
    void on_btn_back_clicked();
    void on_bt_send_clicked();
    void onButtonClicked(QAbstractButton *button);
    void ResultSlot(const QByteArray result);

private:
    Ui::Rs485Manage *ui;
    QButtonGroup *m_pButtonGroup;
    S_QKeyBoard *keyboard;
    RS485 *rs_485;
};

#endif // RS485MANAGE_H
