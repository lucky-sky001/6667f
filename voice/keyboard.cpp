#include "keyboard.h"
#include "view/ui_keyboard.h"
#include <QTimer>
#include <QDesktopWidget>

KeyBoard* KeyBoard::_instance = nullptr;
static bool is_btn_clinked = false;

/*****************************************************************
* 名  称：KeyBoard
* 功 能：键盘ui初始化
* 形 参：parent -> 指定父类窗体（或不指定）
* 返 回：无
* 说 明：一个工程只能创建一个KeyBoard类
******************************************************************/
KeyBoard::KeyBoard(QWidget *parent) : QWidget(parent),
    ui(new Ui::KeyBoard),
    line_edit(nullptr)
{
    ui->setupUi(this);
    ui->gridLayout->setSpacing(8);											//网格间的间距
	ui->gridLayout->setSizeConstraint(QLayout::SetFixedSize);				//设置网格大小模式
                                                             
    str = "";
    mi_str = "";
    line_edit_str = "";
    max_num = 5;
    type = 0;

    const QString btnStyle = "QPushButton{\
            border-image:url(/userdata/Image/phone_bt.png);\
            font: 35px;\
            border:1px;\
            border-radius:6px; \
            padding:1px;  \
        }";
    //QFont font;																//按键字体
    //font.setPixelSize(22);
//    setWindowFlags(Qt::FramelessWindowHint);

    QList<QPushButton*> btns = this->findChildren<QPushButton*>();			//创建按键对象
    foreach (QPushButton *button, btns)
    {
        connect(button, SIGNAL(clicked()), this, SLOT(btn_clicked()));
//        connect(button, SIGNAL(released()), this, SLOT(btn_released()));
        //button->setFont(font);
        button->setStyleSheet(btnStyle);
		
        button->setMaximumSize(300,200);
        button->setMinimumSize(120,100);
    }

    QIcon myicon;
    myicon.addFile(tr("/userdata/Image/del.png"));          //让QIcon对象指向想要的图标
    ui->btnBackspace->setIcon(myicon);                     //给按钮添加图标
    ui->btnBackspace->setIconSize(QSize(60,40));           //重置图标大小
    this->show();

    write_edit_timer = new QTimer(this);
	connect(write_edit_timer, &QTimer::timeout, this, &KeyBoard::TimerSlot);
}

KeyBoard::~KeyBoard(){
    delete ui;
    _instance = nullptr;
}

/*****************************************************************
* 名 称：focusLineEdit
* 功 能：输入焦点设置
* 形 参：edit -> 目标输入窗体
* 返 回：无
******************************************************************/
void KeyBoard::focusLineEdit(QLineEdit *edit)
{
    if(!edit || line_edit == edit)
        return;
    line_edit = edit;
}

/*****************************************************************
* 名 称：btn_clicked
* 功 能：按键回调函数
* 形 参：无
* 返 回：无
* 说 明：信号槽函数
******************************************************************/
void KeyBoard::btn_clicked(){
    if (line_edit == nullptr || line_edit->text().length() + str.length() > max_num)
        return;
    is_btn_clinked = true;
    QPushButton *button = (QPushButton*)sender();
    QString objectName = button->objectName();

    if(line_edit_str.length() != 0 && "btnBackspace" == objectName)
    {
        line_edit_str = line_edit_str.left(line_edit_str.length() - 1);	
    }else{
        line_edit_str += button->text();
    }

    if (objectName == "btnBackspace" && line_edit->text().length() + str.length()> 0)	//清除
    {
        if(str.length()> 0)
        {
            str = str.left(str.length() - 1);
            write_edit_timer->start(5);
        }else{
            line_edit->backspace();	
            // this->update();
            emit UIUpdateSignal();
        }   			
    }
    else if(objectName != "btnBackspace"){																	//数字键
        if(objectName == "btnadd")
        {
            switch(type)
            {
                case 0:                 
                    emit ShowABCUISignal();
                    break;
                case 2:                  
                    emit ShowFloorUISignal();
                    break;
            }    
        }else{
            insertValue(button->text());
            write_edit_timer->start(5);
        }
    }  
}

/*****************************************************************
* 名 称：insertValue
* 功 能：输入按键值至目标窗体
* 形 参：value - 输入值
* 返 回：无
******************************************************************/
void KeyBoard::insertValue(const QString value){
    if (line_edit->text().length() + str.length() < max_num)
    {
        str += value;
        mi_str += "*";
//        line_edit->insert(value);    
    }       
}

void KeyBoard::SetMaxNum(const int index)
{
    max_num = index;
}

void KeyBoard::TimerSlot()
{
    write_edit_timer->stop();
    switch(type)
    {
        case 0:
        case 2:
            line_edit->insert(str);
            break;
        case 1:
            line_edit->insert(mi_str);
            break;
    }

    str = "";
    mi_str = "";
    // this->update();
    emit UIUpdateSignal();
}

void KeyBoard::resizeEvent(QResizeEvent *)
{
   ui->gridLayout->setSizeConstraint(QLayout::SetFixedSize);				//设置网格大小模式
   show();
}

void KeyBoard::SetType(const int type_)
{
    type = type_;
    switch(type)
    {
        case 1:
            ui->btnadd->setText("#");
            break;
        case 2:
            ui->btnadd->setText("切换楼层");
            break;
    }
}

void KeyBoard::CleanEdit()
{
    line_edit_str = "";
}
