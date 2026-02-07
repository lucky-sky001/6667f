#include "selectwidget.h"
#include "view/ui_selectwidget.h"
#include <QIcon>
#include <QDebug>
#include <QProcess>

SelectWidget::SelectWidget(QWidget *parent,const int widget_type) :
    QWidget(parent),
    ui(new Ui::SelectWidget)
{
    ui->setupUi(this);
	setStyleSheet("background: white");

    type = widget_type;
    ui->top_bg_label->setStyleSheet("border-image:url(/userdata/Image/bg.jpg)");
    
    ui->lineEdit->setAlignment( Qt::AlignHCenter | Qt::AlignVCenter);
	ui->lineEdit->setFocusPolicy(Qt::NoFocus);
    ui->lineEdit->setReadOnly(true);

    ui->position_label->setAlignment( Qt::AlignHCenter | Qt::AlignVCenter);

    //数字键盘类
    key_board = key_board->getInstance(this);
    key_board->focusLineEdit(ui->lineEdit);
    key_board->setStyleSheet("background: transparent");
    connect(key_board, SIGNAL(UIUpdateSignal()),this, SLOT(UIUpdateSlot()));

    //返回键
    QIcon return_icon;
    return_icon.addFile(tr("/userdata/Image/return.png"));   	//让QIcon对象指向想要的图标
    ui->bt_return->setIcon(return_icon);  

    key_board->SetType(type);
    switch(type){
        case 0:                                                 //选择楼层界面
            ui->lineEdit->setPlaceholderText("请输入门牌号");

            //字母键盘类
            letter_key_board = letter_key_board->getInstance(this);
            letter_key_board->focusLineEdit(ui->lineEdit);
            letter_key_board->hide();
            connect(letter_key_board, SIGNAL(UIUpdateSignal()),this, SLOT(UIUpdateSlot()));
            connect(key_board, SIGNAL(ShowABCUISignal()),this, SLOT(ShowABCUISlot()));            
            break;
        case 1:                                                 //密码验证界面
            ui->lineEdit->setPlaceholderText("请输入密码");
            key_board->SetMaxNum(8);
            letter_key_board = nullptr;
            break;
        case 2:                                                 //拨打电话界面
            break;
    }

    bt_call = new QPushButton(this);
    connect(bt_call, SIGNAL(clicked()), this, SLOT(bt_call_clicked()));
    bt_call->setStyleSheet("color:rgb(255, 255, 255);font: 36px ;border-radius: 36px;background:#51A2FF;border:none;");
    switch(type){
        case 1:                                                 //密码验证界面
            bt_call->setText("确认");
            break;
        case 0:                                                 //选择楼层界面
        case 2:                                                 //拨打电话界面
            QIcon phone_icon;                                                           //呼叫键
            phone_icon.addFile(tr("/userdata/Image/phone_call.png"));   //让QIcon对象指向想要的图标
            bt_call->setIcon(phone_icon);
            bt_call->setText("呼叫");
            break;
    }

    promp_lanel = new QLabel(this);
    promp_lanel->setAlignment(Qt::AlignCenter);
    promp_lanel->setStyleSheet("background: transparent;color:red;font:32px");
    promp_lanel->setVisible(false);

    promp_timer = new QTimer(this);
    connect(promp_timer, &QTimer::timeout, this, &SelectWidget::ClosePrompSlot);

    qDebug() << "new " << this << "widget_type = " << type;
}

SelectWidget::~SelectWidget()
{
    qDebug() << "delete " << this << "widget_type = " << type;
    delete ui;
}

void SelectWidget::resizeEvent(QResizeEvent *)
{
    ui->top_bg_label->setGeometry(0,0,width(), height());
    ui->head_label->setGeometry(0,height()/18,width(),height()*0.046);
    ui->position_label->setGeometry(0,(ui->head_label->geometry().y()+ ui->head_label->height()+20),width(),height()*0.042);
    ui->lineEdit->setGeometry(0,(ui->position_label->geometry().y()+ ui->position_label->height()+20),width(),height()*0.042);
    ui->bt_return->setGeometry(10,10,width()/5,height()/20);
    ui->bt_return->setIconSize(QSize(40,ui->bt_return->height()));       //重置图标大小
    key_board->setGeometry(50,(ui->lineEdit->height()+250),(width()-100), (height()/2-200)); 
    if(letter_key_board)
    {
        letter_key_board->setGeometry(0,(height()/2+120),width(), (height()/2-120));  
    }
    bt_call->setGeometry(90,(height()-200),(width()-180), 110);
    bt_call->setIconSize(QSize(50,bt_call->height()/3));

    switch(type){
        case 0:                                                 //选择楼层界面
        case 2:                                                 //拨打电话界面
            promp_lanel->setGeometry(0,(height()-92),width(), 90);
            break;
        case 1:                                                 //密码验证界面
            promp_lanel->setGeometry(0,(height()-400),width(), 90);
            break;
    }
}

void SelectWidget::on_bt_return_clicked()
{
    if(type == 1 || type == 2)
    {
        key_board->CleanEdit();
    }
	emit ReturnMainView();
}

void SelectWidget::bt_call_clicked()
{
    int min_size = 3;
    switch(type){
        case 0:                                                 //选择楼层界面
        case 1:
            min_size = 3;
            break;
        case 2:
            min_size = 8;
            break;
    }
    if(ui->lineEdit->text().length() < min_size)
    {
        QString promp_str = "请至少输入" + QString::number(min_size) + "位数!";
        PromptSlot(promp_str);
        this->update();
        return;
    }

    this->update();
    PromptSlot("请求中，请稍候");
    bt_call->setEnabled(false);
    switch(type){
        case 0:                                                 //选择楼层界面
        case 2:
            break;
        case 1:                                                 //密码验证界面
            emit PhoneCallSign(key_board->line_edit_str);
            break;
    }

}

void SelectWidget::SetHeadLabel(const QString str)
{
    ui->head_label->setText(str);
}

void SelectWidget::SetPositionLabel(const QString str)
{
    ui->position_label->setText(str);
}

void SelectWidget::ClosePrompSlot()
{
    promp_timer->stop();
    promp_lanel->setText("");
    promp_lanel->setVisible(false);
}

void SelectWidget::PromptSlot(const QString str)
{
    promp_lanel->setText(str);
    promp_lanel->setVisible(true);

    //promp_timer->start(5000);
}

void SelectWidget::SetBtEnable(const bool index)
{
    bt_call->setEnabled(index);
}

void SelectWidget::UIUpdateSlot()
{
    this->update();
}

void SelectWidget::ShowABCUISlot()
{
    if(!letter_key_board)
    {
        return;
    }
    if(promp_lanel->isVisible())
    {
        promp_lanel->hide();
    }
    if(!letter_key_board->isVisible())
    {
        letter_key_board->show();
    }else{
        letter_key_board->hide();
    }
    this->update();
}


void SelectWidget::ReturnPromptSlot(const QString str)
{
    PromptSlot(str);
    this->update();
    bt_call->setEnabled(true);
    return;
}