/*****************************************************************
* 模块名  称：selectwidget.h selectwidget.cpp
* 模块说明：选择通话对象的界面显示与响应
* 模块功能：选择楼层地址进行呼叫
* 使用说明：无
******************************************************************/
#ifndef SELECTWIDGET_H
#define SELECTWIDGET_H

#include <QWidget>
#include <QPushButton>
#include "keyboard.h"
#include "letterkeyboard.h"
#include <QLabel>

namespace Ui {
class SelectWidget;
}

class SelectWidget : public QWidget
{
    Q_OBJECT

public:
    explicit SelectWidget(QWidget *parent = nullptr,const int widget_type = 0);
    ~SelectWidget();
    void SetHeadLabel(const QString str);
    void SetBtEnable(const bool index);
    void SetPositionLabel(const QString str);
	
signals:
/*****************************************************************
* 名  称：PhoneCall
* 功 能：发送呼叫信号
* 形 参：无
* 说 明：本函数作为发送呼叫信号需在主界面为其连接槽函数（回调）即可
		 用户无需调用
******************************************************************/
    void PhoneCallSign(const QString floor);

/*****************************************************************
* 名  称：ReturnMainView
* 功 能：返回主界面
* 形 参：无
* 说 明：本函数作为请求信号需在主界面为其连接槽函数（回调）即可
		 用户无需调用
******************************************************************/
	void ReturnMainView();

public slots:    
    void PromptSlot(const QString str);
    void UIUpdateSlot();
    void ShowABCUISlot();
    void ReturnPromptSlot(const QString str);

private slots:
    void on_bt_return_clicked();
    void bt_call_clicked();
    void ClosePrompSlot();

protected:
    void resizeEvent(QResizeEvent *);

private:
    Ui::SelectWidget *ui;
    KeyBoard *key_board;
    LetterKeyBoard *letter_key_board;
    QTimer *promp_timer;			//关门定时
    QLabel *promp_lanel;
    QPushButton *bt_call;
    int type;
};

#endif // SELECTWIDGET_H
