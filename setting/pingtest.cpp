#include "pingtest.h"
#include "ui_pingtest.h"

PingTest::PingTest(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::PingTest)
{
    ui->setupUi(this);
    this->showFullScreen();
    this->hide();
    setAttribute(Qt::WA_StyledBackground,true);
    pingthread = new PingThread();
    connect(pingthread, SIGNAL(SigPingFinished(QString,QString)), this ,SLOT(SlotPingFinished(QString,QString)));

    keyboard = new S_QKeyBoard(this);
    keyboard->setMinimumHeight(400);
    keyboard->hide();

}

PingTest::~PingTest()
{
    if(pingthread != nullptr)
    {
        connect(pingthread, SIGNAL(finished()), pingthread, SLOT(deleteLater()));
//        pingthread->exit(0);
    }
    delete ui;
}

void PingTest::SlotPingFinished(QString interface, QString result)
{
    if(!result.contains("ttl=") && !result.contains("TTL="))
    {
        ui->result_view->append("Ping 失败");
    }

    ui->result_view->append(result);

}

void PingTest::setCurrentNetStatus(bool net4G, bool netWiFi, bool netEth)
{
	status4g = net4G;
	statusWiFi = netWiFi;
	statusEth = netEth;
}


void PingTest::on_btn_ping_clicked()
{
	ui->result_view->clear();
    QString address = ui->address->text();
    QString interface;
    if(ui->net_interface->currentText().contains("4G"))
    {
        interface = "ppp0";
    }
    else if(ui->net_interface->currentText().contains("WIFI"))
    {
        interface = "wlan0";
    }
    else
    {
        interface = "eth0";
    }

    if(pingthread->setThread(interface, address,5))
    {
        pingthread->start(QThread::LowestPriority);
    }     
    else {
        ui->result_view->setText("当前ping测试进行中...");
    }
}


void PingTest::on_btn_back_clicked()
{
    hide();
    emit signal_back_ping();
}
