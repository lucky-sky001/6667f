#include "admindebug.h"
#include "ui_admindebug.h"
#include "messagebox.h"

AdminDebug::AdminDebug(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::AdminDebug)
{
    ui->setupUi(this);
    setAttribute(Qt::WA_StyledBackground,true);
    setWindowFlags(Qt::FramelessWindowHint);
    this->hide();
    
    ui->widget_input_pwd->hide();
    connect(ui->btn_link, SIGNAL(clicked()), this, SLOT(SlotClickLink()));
    connect(ui->btn_cancel, SIGNAL(clicked()), this, SLOT(SlotClickCancel()));
    connect(ui->btn_back, SIGNAL(clicked()), this ,SLOT(SlotClickBack()));

    connect(ui->btn_close, SIGNAL(clicked()), this, SLOT(SlotClickclose()));
    connect(ui->btn_open, SIGNAL(clicked()), this, SLOT(SlotClickopen()));
}

AdminDebug::~AdminDebug()
{
    delete ui;
}

void AdminDebug::SlotClickLink()
{
    QString password;
    password = ui->lineEdit->text();
    if(password == "86337898")
    {
        ui->widget_input_pwd->hide();
        system("/usr/bin/adbd &");
        system("systemctl start adbd &");
        QString str = "已打开开发者模式 ";

        MessageBox msg;
        msg.setWindowTitle("提示");
        msg.setText(str);
        msg.exec();
    }
    else {
        QString str = "密码错误 ";

        MessageBox msg;
        msg.setWindowTitle("提示");
        msg.setText(str);
        msg.exec();
    }
    ui->lineEdit->clear();


}

void AdminDebug::SlotClickCancel()
{
    ui->lineEdit->clear();
    ui->widget_input_pwd->hide();
}

void AdminDebug::SlotClickBack()
{
   hide();
   emit signal_back_admindebug();

}

void AdminDebug::SlotClickclose()
{
    system("killall adbd");
    QString str = "已关闭开发者模式 ";

    MessageBox msg;
    msg.setWindowTitle("提示");
    msg.setText(str);
    msg.exec();
}

void AdminDebug::SlotClickopen()
{

    ui->widget_input_pwd->show();

}


