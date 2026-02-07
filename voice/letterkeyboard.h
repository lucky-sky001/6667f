/*****************************************************************
* 模块名  称：selectwidget.h selectwidget.cpp
* 模块说明：虚拟键盘模块
* 模块功能：虚拟键盘的功能实现与界面实现
* 使用说明：无
******************************************************************/
#ifndef LETTERKEYBOARD_H
#define LETTERKEYBOARD_H

#include <QLabel>
#include <QLineEdit>
#include <QMutex>
#include <QTimer>

QT_BEGIN_NAMESPACE
namespace Ui{ class LetterKeyBoard;}
QT_END_NAMESPACE

class LetterKeyBoard : public QWidget
{
    Q_OBJECT

public:
    explicit LetterKeyBoard(QWidget *parent = nullptr);
    ~LetterKeyBoard();
    QString line_edit_str;

    static LetterKeyBoard* getInstance(QWidget *parent = nullptr)		//单例模式
    {
        static QMutex mutex;
        if (!_instance) {
            QMutexLocker locker(&mutex);
            if (!_instance) {
                _instance = new LetterKeyBoard(parent);
            }
        }
        return _instance;
    }
    void SetMaxNum(const int index);
    void focusLineEdit(QLineEdit *edit);
    void CleanEdit();

protected:
    void resizeEvent(QResizeEvent *);

signals:
    void UIUpdateSignal();

private slots:
	void TimerSlot();
    void btn_clicked();

private:
	void insertValue(const QString value);
    Ui::LetterKeyBoard *ui;
    static LetterKeyBoard* _instance;
    QLineEdit *line_edit;
    QString str;
    QLabel *bg;

    QTimer *write_edit_timer;	
    int max_num;		
};

#endif // KEYBOARD_H
