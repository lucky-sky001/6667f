#include "relaymanage.h"
#include "ui_relaymanage.h"
#include <QPainter>
#include <QStyleOption>
#include <QDebug>

RelayManage::RelayManage(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::RelayManage)
{
    setAttribute(Qt::WA_StyledBackground,true);
    setWindowFlags(Qt::FramelessWindowHint);
    setStyleSheet("background: white");
    ui->setupUi(this);
    this->hide();

    is_open_relay = false;
    is_open_relay1 = false;
}

RelayManage::~RelayManage()
{
    delete ui;
}

void RelayManage::paintEvent(QPaintEvent *)
{
    QStyleOption opt;
    opt.init(this);
    QPainter p(this);
    style()->drawPrimitive(QStyle::PE_Widget, &opt, &p, this);
}

void RelayManage::resizeEvent(QResizeEvent *)
{
}

void RelayManage::on_btn_back_clicked()
{
    this->hide();
    emit signal_back();
}

void RelayManage::on_bt_relay_clicked()
{
    if(is_open_relay)
    {
        if(is_open_relay)
        {
            control_relay(0);
            ui->bt_relay->setText("打开继电器1");
            is_open_relay = !is_open_relay;
        }
    }else{
        if(!is_open_relay)
        {
            control_relay(1);
            ui->bt_relay->setText("关闭继电器1");
            is_open_relay = !is_open_relay;
        }
    }
}

void RelayManage::on_bt_relay_1_clicked()
{
    if(is_open_relay1)
    {
        if(is_open_relay1)
        {
            control_relay(1);
            ui->bt_relay_1->setText("打开继电器2");
            is_open_relay1 = !is_open_relay1;
        }
    }else{
        if(!is_open_relay1)
        {
            control_relay1(1);
            ui->bt_relay_1->setText("关闭继电器2");
            is_open_relay1 = !is_open_relay1;
        }
    }
}
