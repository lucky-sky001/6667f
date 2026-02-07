#ifndef S_QKeyBoard_H
#define S_QKeyBoard_H

//#include "basewidget.h"

#include <QLabel>
#include <QLineEdit>
#include <QMouseEvent>
#include <QPainter>
#include <QStyleOption>

namespace Ui
{
class S_QKeyBoard;
}

class S_QKeyBoard : public QWidget
{
    Q_OBJECT
public:
    explicit S_QKeyBoard(QWidget *parent = nullptr);
    ~S_QKeyBoard();

    static S_QKeyBoard* getInstance()
    {
        if (!_instance) {
            _instance = new S_QKeyBoard;
        }
        return _instance;
    }

    void focusLineEdit(QLineEdit *edit);
    void showPanel();
    void hidePanel();

protected:
    void resizeEvent(QResizeEvent *);

private:
    Ui::S_QKeyBoard *ui;
    static S_QKeyBoard* _instance;
    bool isShiftOn;
    QLineEdit *lineEdit;
    QPoint mousePoint;
    bool mousePressed;
    QRect availableGeometry;

    void changeInputType(bool caps);
    void insertValue(const QString &value);

protected:
    void mouseMoveEvent(QMouseEvent *event);
    void mouseReleaseEvent(QMouseEvent *event);
    void mousePressEvent(QMouseEvent *event);

private slots:
    void slot_onApplicationFocusChanged(QWidget *, QWidget *);
    void btn_clicked();
};

#endif // S_QKeyBoard_H
