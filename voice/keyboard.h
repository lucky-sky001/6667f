/*****************************************************************
* 模块名  称：selectwidget.h selectwidget.cpp
* 模块说明：虚拟键盘模块
* 模块功能：虚拟键盘的功能实现与界面实现
* 使用说明：无
******************************************************************/
#ifndef KEYBOARD_H
#define KEYBOARD_H

#include <QLabel>
#include <QLineEdit>
#include <QMutex>
#include <QTimer>

QT_BEGIN_NAMESPACE
namespace Ui{ class KeyBoard;}
QT_END_NAMESPACE

class KeyBoard : public QWidget
{
    Q_OBJECT

public:
    explicit KeyBoard(QWidget *parent = nullptr);
    ~KeyBoard();
    QString line_edit_str;

    static KeyBoard* getInstance(QWidget *parent = nullptr)		//单例模式
    {
        static QMutex mutex;
        if (!_instance) {
            QMutexLocker locker(&mutex);
            if (!_instance) {
                _instance = new KeyBoard(parent);
            }
        }
        return _instance;
    }
    void SetMaxNum(const int index);
    void focusLineEdit(QLineEdit *edit);
    void SetType(const int type_);
    void CleanEdit();

protected:
    void resizeEvent(QResizeEvent *);

signals:
    void UIUpdateSignal();
    void ShowABCUISignal();
    void ShowFloorUISignal();

private slots:
	void TimerSlot();
    void btn_clicked();		

private:
	void insertValue(const QString value);
    Ui::KeyBoard *ui;
    static KeyBoard* _instance;
    QLineEdit *line_edit;
    QString mi_str;
    QString str;

    QTimer *write_edit_timer;	
    int max_num;
    int type;               //0:选择楼栋界面  1:输入密码界面  2：输入电话界面
};

#endif // KEYBOARD_H
