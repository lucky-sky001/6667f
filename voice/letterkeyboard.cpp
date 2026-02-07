#include "letterkeyboard.h"
#include "view/ui_letterkeyboard.h"
#include <QTimer>
#include <QDesktopWidget>

LetterKeyBoard* LetterKeyBoard::_instance = nullptr;
static bool is_btn_clinked = false;

/*****************************************************************
* 名  称：LetterKeyBoard
* 功 能：键盘ui初始化
* 形 参：parent -> 指定父类窗体（或不指定）
* 返 回：无
* 说 明：一个工程只能创建一个LetterKeyBoard类
******************************************************************/
LetterKeyBoard::LetterKeyBoard(QWidget *parent) : QWidget(parent),
    bg(new QLabel(this)),
    ui(new Ui::LetterKeyBoard),
    line_edit(nullptr)
{
    bg->setStyleSheet("border-image:url(/userdata/Image/abc_bg.png)");
    ui->setupUi(this);
    // ui->gridLayout->setSpacing(8);											//网格间的间距
	// ui->gridLayout->setSizeConstraint(QLayout::SetFixedSize);				//设置网格大小模式
    																		//按键样式
    str = "";
    line_edit_str = "";
    max_num = 5;

    const QString btnStyle = "QPushButton{\
            font: 35px;\
            border:2px;\
            border-radius:6px; \
            padding:1px;  \
        }";

    QList<QPushButton*> btns = this->findChildren<QPushButton*>();			//创建按键对象
    foreach (QPushButton *button, btns)
    {
        connect(button, SIGNAL(clicked()), this, SLOT(btn_clicked()));
        button->setStyleSheet(btnStyle);
		
        button->setMaximumSize(74,85);
        button->setMinimumSize(74,85);
    }
    this->show();

    write_edit_timer = new QTimer(this);
	connect(write_edit_timer, &QTimer::timeout, this, &LetterKeyBoard::TimerSlot);
}

LetterKeyBoard::~LetterKeyBoard(){
    delete ui;
    _instance = nullptr;
}

/*****************************************************************
* 名 称：focusLineEdit
* 功 能：输入焦点设置
* 形 参：edit -> 目标输入窗体
* 返 回：无
******************************************************************/
void LetterKeyBoard::focusLineEdit(QLineEdit *edit)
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
void LetterKeyBoard::btn_clicked(){
    if (line_edit == nullptr || line_edit->text().length() + str.length() > max_num)
        return;
    is_btn_clinked = true;
    QPushButton *button = (QPushButton*)sender();
    QString objectName = button->objectName();

    if(line_edit_str.length() != 0)
    {
        line_edit_str = line_edit_str.left(line_edit_str.length() - 1);	
    }else{
        line_edit_str += button->text();
    }

    insertValue(button->text());
    write_edit_timer->start(5); 
}

/*****************************************************************
* 名 称：insertValue
* 功 能：输入按键值至目标窗体
* 形 参：value - 输入值
* 返 回：无
******************************************************************/
void LetterKeyBoard::insertValue(const QString value){
    if (line_edit->text().length() + str.length() < max_num)
    {
        str += value;  
    }       
}

void LetterKeyBoard::SetMaxNum(const int index)
{
    max_num = index;
}

void LetterKeyBoard::TimerSlot()
{
    write_edit_timer->stop();
    line_edit->insert(str);
    str = "";
    emit UIUpdateSignal();
}

void LetterKeyBoard::resizeEvent(QResizeEvent *)
{
//    ui->gridLayout->setSizeConstraint(QLayout::SetFixedSize);				//设置网格大小模式
   bg->resize(this->size());
   show();
}

void LetterKeyBoard::CleanEdit()
{
    line_edit_str = "";
}
