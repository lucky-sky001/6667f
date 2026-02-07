#ifndef PINGTEST_H
#define PINGTEST_H

#include <QDialog>
#include "qtkeyboard.h"
#include "setthingspart/network/pingthread.h"

namespace Ui {
class PingTest;
}

class PingTest : public QDialog
{
    Q_OBJECT

public:
    explicit PingTest(QWidget *parent = nullptr);
    ~PingTest();

	void setCurrentNetStatus(bool net4G, bool netWiFi, bool netEth);

private slots:
    void on_btn_ping_clicked();

    void on_btn_back_clicked();
    void SlotPingFinished(QString interface, QString result);

signals:
    void signal_back_ping();

private:
    Ui::PingTest *ui;
    S_QKeyBoard *keyboard;
    PingThread *pingthread;


	bool status4g;
	bool statusWiFi;
	bool statusEth;
};

#endif // PINGTEST_H
