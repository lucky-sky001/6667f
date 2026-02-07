#include "wgmanage.h"
#include "ui_wgmanage.h"
#include <QPainter>
#include <QStyleOption>
#include <QDebug>

WgManage::WgManage(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::WgManage)
{
    setAttribute(Qt::WA_StyledBackground,true);
    setWindowFlags(Qt::FramelessWindowHint);
    setStyleSheet("background: white");
    ui->setupUi(this);
    this->hide();

    is_open_wg26 = false;
    is_open_wg34 = false;

    keyboard = new S_QKeyBoard(this);
    keyboard->setMinimumHeight(500);
    keyboard->focusLineEdit(ui->lineEdit);
    keyboard->hide();

    connect(&wiegand, SIGNAL(ReadWdResultSign(QString)), this, SLOT(ReadWdResultSlot(QString)));
}

WgManage::~WgManage()
{
    if(keyboard != nullptr)
    {
        keyboard->hidePanel();
        delete keyboard;
    }
    delete ui;
}

void WgManage::paintEvent(QPaintEvent *)
{
    QStyleOption opt;
    opt.init(this);
    QPainter p(this);
    style()->drawPrimitive(QStyle::PE_Widget, &opt, &p, this);
}

void WgManage::resizeEvent(QResizeEvent *)
{
}

void WgManage::on_btn_back_clicked()
{
    wiegand.StopRecive();
    this->hide();
    ui->lineEdit->clear();
    ui->read_text->clear(); 
    emit signal_back();
}

void WgManage::StartShow()
{
    ui->read_text->clear();
    wiegand.StartRecive();
}

void WgManage::on_bt_wg26_clicked()
{
    ui->bt_wg26->setEnabled(false);
    int ret = wiegand.send_wg26(ui->lineEdit->text().toInt());
    if(ret >= 0)
    {
        ui->read_text->append("wg26发送成功！");
    }
    else {
        ui->read_text->append("wg26发送失败！");
    }
    ui->bt_wg26->setEnabled(true);
}

void WgManage::on_bt_wg34_clicked()
{
    ui->bt_wg34->setEnabled(false);
    int ret = wiegand.send_wg34(ui->lineEdit->text().toInt());
    if(ret >= 0)
    {
        ui->read_text->append("wg34发送成功！");
    }
    else {
        ui->read_text->append("wg34发送失败！");
    }
    ui->bt_wg34->setEnabled(true);
}

void WgManage::ReadWdResultSlot(QString reslut)
{
    ui->read_text->append(reslut);
}
