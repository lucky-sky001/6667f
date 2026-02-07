#include "rs485manage.h"
#include "ui_rs485manage.h"
#include <QPainter>
#include <QStyleOption>

Rs485Manage::Rs485Manage(QWidget *parent) : QWidget(parent),
    ui(new Ui::Rs485Manage)
{
    setAttribute(Qt::WA_StyledBackground,true);
    setWindowFlags(Qt::FramelessWindowHint);
    setStyleSheet("background: white");
    ui->setupUi(this);
    this->hide();

    keyboard = new S_QKeyBoard(this);
    keyboard->setMinimumHeight(500);
    keyboard->focusLineEdit(ui->lineEdit);
    keyboard->hide();

    m_pButtonGroup = new QButtonGroup(this);
    m_pButtonGroup->addButton(ui->recive_radio);
    m_pButtonGroup->addButton(ui->send_radio);
    connect(m_pButtonGroup, SIGNAL(buttonClicked(QAbstractButton*)), this, SLOT(onButtonClicked(QAbstractButton*)));

    QString style("QRadioButton::indicator {width: 25px; height: 25px;border-radius:25px;} \
                   QRadioButton::indicator:unchecked {image:url(/userdata/TelpoDemoSDK/radio_unchecked.jpg);} \
                   QRadioButton::indicator:checked {image:url(/userdata/TelpoDemoSDK/radio_checked.jpg);}");

    ui->recive_radio->setStyleSheet(style);
    ui->send_radio->setStyleSheet(style);

    rs_485 = new RS485();
    connect(rs_485, SIGNAL(ResultSign(const QByteArray)), this, SLOT(ResultSlot(const QByteArray)));
}

Rs485Manage::~Rs485Manage()
{
    if(keyboard != nullptr)
    {
        keyboard->hidePanel();
        delete keyboard;
    }
    rs_485->rs485_close();
    delete rs_485;
    delete ui;
}

void Rs485Manage::paintEvent(QPaintEvent *)
{
    QStyleOption opt;
    opt.init(this);
    QPainter p(this);
    style()->drawPrimitive(QStyle::PE_Widget, &opt, &p, this);
}

void Rs485Manage::resizeEvent(QResizeEvent *)
{
}

void Rs485Manage::on_btn_back_clicked()
{
    rs_485->rs485_close();
    this->hide();
    ui->lineEdit->clear();
    ui->read_text->clear(); 
    ui->send_radio->setChecked(true);
    ui->recive_radio->setChecked(false);
    ui->bt_send->setEnabled(true);
    ui->lineEdit->setEnabled(true); 
    emit signal_back();
}

void Rs485Manage::on_bt_send_clicked()
{ 
    int ret = rs_485->rs485_sent(ui->lineEdit->text().toLatin1());
    if(ret){
        qDebug()<<"rs485_ctl fail";
        rs_485->rs485_close();
        Rs485Init();
        return ;
    }
    ui->read_text->append("485发送成功");
}

void Rs485Manage::onButtonClicked(QAbstractButton *button)
{
    int ret  = -1;
    if("发送" == button->text())
    {
        ui->bt_send->setEnabled(true);
        ui->lineEdit->setEnabled(true); 
        ret = rs_485->SwitchMode(RS485_Status::SEND);
        if(ret == -1){
            qDebug()<<"SwitchMode fail";
            rs_485->rs485_close();
            Rs485Init();
        }
    }else{
        ui->bt_send->setEnabled(false);
        ui->lineEdit->setEnabled(false); 
        ret = rs_485->SwitchMode(RS485_Status::RECIVE);
        if(ret == -1){
            qDebug()<<"SwitchMode fail";
            rs_485->rs485_close();
            Rs485Init();
        }
    }
}

int Rs485Manage::Rs485Init()
{
    int ret = -1;
    ret = rs_485->rs485_init(115200);
    if(ret < 0)
    {
        ui->read_text->append("打开485失败");
        qDebug()<<"Open rs485_fd fail";
    }else{
        ui->read_text->append("打开485成功");
        qDebug()<<"Open rs485_fd success";
    }

    ret = rs_485->SwitchMode(RS485_Status::SEND);
    if(ret == -1){
        qDebug()<<"SwitchMode fail";
        rs_485->rs485_close();
        Rs485Init();
    }
    return ret;
}

void Rs485Manage::ResultSlot(const QByteArray result)
{
    ui->read_text->append(QString(result));
}