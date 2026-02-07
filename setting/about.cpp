#include "ui_about.h"
#include "about.h"
#include <QString>
#include <QPainter>
#include <QStyleOption>
#include "setthingspart/checkSN/vendor_storage.h"
#include <QFile>
#include <QTextStream>
#include <unistd.h> 
#include <QDebug>
#include "setting.h"

#define COMPILE_VER_FILE "/userdata/app/com.telpo.face/faceapp_version.txt"
#define ITUDE_FILE_PATH "/userdata/app/com.telpo.face/longlatitude.txt"        //文件路径

About::About(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::About)
{
    ui->setupUi(this);
    setAttribute(Qt::WA_StyledBackground,true);
    this->hide();
    setStyleSheet("background: white");
    this->connect(ui->btn_back, SIGNAL(clicked()),this,SLOT(SlotClickBack()));
    setAppVersion(QString("V%1.%2").arg(QCoreApplication::organizationName(), QCoreApplication::applicationVersion()));
 
 	QString sysver = Setthingspart::getInstance().getSystemVersion();
    setSysVersion(sysver);

    //获取设备SN
    QString SN = Setthingspart::getInstance().getSN();
    setSN(SN);

    //显示应用编译版本
    QString compileVer("");
    QFile file(COMPILE_VER_FILE);
    if(file.open(QIODevice::ReadWrite)){
        compileVer = file.readAll();
        compileVer.remove("\n");
        file.close();
    }
    ui->appCompileVer->setText(compileVer);

    printf("[ %s %d ]----------------------\n",__func__,__LINE__);

    system("rm /var/lock/LCK..ttyUSB2");
    system("rm /var/lock/LCK..ttyUSB1");

    //4G串口
    fourG_serial = new QSerialPort(this);
    QObject::connect(fourG_serial, &QSerialPort::readyRead, this, &About::SlotReadSerialData);


    iccidtimer = new QTimer(this);
    iccidtimer->setSingleShot(true);
    connect(iccidtimer, SIGNAL(timeout()), this, SLOT(SlotSendSerialData()));
    iccidtimer->start(30*1000);

    QStringList devpath_baudrate = getUSBSerialPort();
    if(!devpath_baudrate.empty()) {
        QString devpath = devpath_baudrate.at(0);
        index4G = devpath.back().toLatin1();
        index4G -= 1;
        printf("[%s:%d]-----------index4G:%d\n",__func__,__LINE__,index4G);
    }

}

About::~About()
{
    delete ui;
}

void About::SlotClickBack()
{
    this->hide();
    emit signal_back_about();

}

void About::setAppVersion(const QString &version)
{
    ui->appVertoShow->setText(version);
}

void About::setSysVersion(const QString &version)
{
    ui->sysVertoShow->setText(version);
}

void About::setAllVersion(QString &SysVer, QString &AppVer, QString &faceVer)
{
    ui->appVertoShow->setText(AppVer);
    ui->sysVertoShow->setText(SysVer);
//    ui->label_faceVertoShow->setText(faceVer);
}

void About::setSN(const QString &SN)
{
    ui->snToShow->setText(SN);
}

void About::resizeEvent(QResizeEvent *)
{
}

void About::SetFaceVersion(const QString version)
{
    ui->ASFShow->setText(version);
}

void About::SetNFCVersionSlot(int version)
{
    QString str = "V" + QString::number(version);
    ui->NFCShow->setText(str);
}

void About::setTemMesureVersion(const QString &version)
{
    ui->TemVerShow->setText(version);
}

void About::setTemServiceMesureVersion(const QString &version)
{
    ui->TemVerShow_2->setText(version);
}

void About::SlotSendSerialData()
{
    iccidtimer->stop();
    if(fourGBO>5)
        return ;
    if(index4G == 50)
        sendAtcmd("AT+ICCID");
    else    //49
        sendAtcmd("AT+CICCID");
    iccidtimer->start(10000);
    
    
}

void About::sendAtcmd(QString cmd)
{
    QString devpath("/dev/ttyUSB2");
    int baudrate = 115200;

    QStringList devpath_baudrate = getUSBSerialPort();
    if(!devpath_baudrate.empty()) {
        devpath = devpath_baudrate.at(0);
        char index = devpath.back().toLatin1();
        index -= 1;
        devpath.replace(devpath.size()-1, 1, QChar(index));

        int baud = devpath_baudrate.at(0).toInt();
        if(baud > 0)
            baudrate = baud;

    }
    if(!fourG_serial->isOpen()) {
        //设置串口名
        fourG_serial->setPortName(devpath);
        //打开串口
        if(!fourG_serial->open(QIODevice::ReadWrite))
            return;

        //设置波特率
        fourG_serial->setBaudRate(baudrate);
        //设置数据位数
        fourG_serial->setDataBits(QSerialPort::Data8);
        //设置奇偶校验
        fourG_serial->setParity(QSerialPort::NoParity);
        //设置停止位
        fourG_serial->setStopBits(QSerialPort::OneStop);
        //设置流控
        fourG_serial->setFlowControl(QSerialPort::NoFlowControl);
        qDebug() << "!fourG_serial->isOpen() " ;
    }
    else
        qDebug() << "fourG_serial->isOpen() " ;
    

    char *send_cmd = NULL ;
    cmd.append("\r\n");
    QByteArray ba = cmd.toLatin1();
    send_cmd = ba.data();

    fourG_serial->write(send_cmd);
    
}

/**
 * @brief 4G模块串口接收数据
 */
void About::SlotReadSerialData()
{
    fourGBO++;
    QByteArray buf;

    buf = fourG_serial->readAll();
    QString str = QString(buf);

    buf.clear();

    printf("---------------------------------fourG reset receive: %s\n",str.toStdString().data());
    qDebug() << "SlotReadSerialData fourG reset receive: " << str ;
    bool rel1=str.contains("AT+ICCID", Qt::CaseInsensitive);
    if(rel1 && str.size() < 20)
    {
        if(fourGBO == 6)
        {
           printf("[%s:%d]-----------\n",__func__,__LINE__);
            fourG_serial->close();
           
        }
        return; 
    }

    QStringList list = str.split(":");
    bool rel;
    rel=str.contains("ICCID", Qt::CaseInsensitive);
    if(rel ==true)
    {
        fourGBO--;
        if (list.size() == 2)
        {
            QString iccidstr = list.at(1);
            QStringList iccidlist = iccidstr.split("\n");
            if(iccidlist.size() > 0)
            {
                fourGBO = 6;
                ui->iccidToShow->setText(iccidlist.at(0));
                emit IccidSLGNAL(iccidlist.at(0));
                fourG_serial->close();
                return;
            }
            
        }
    }

}

/**
 * add by lizk 20211228: 兼容SIM7600CE和A7600C模块
 *
 * @brief 获取4G模块数据通讯端口
 * @return 返回节点路径和波特率。例如：{"/dev/ttyUSB1", "115200"}
 */
#define SCRIPT_SIMCOM_PPPD "/etc/ppp/peers/simcom-pppd"
QStringList About::getUSBSerialPort(void)
{
    QStringList devpath_buadrate("");
    QFile file(SCRIPT_SIMCOM_PPPD);
    if(file.exists()) {
        file.open( QIODevice::ReadOnly | QIODevice::Text );
        QTextStream txtInput(&file);
        while (!txtInput.atEnd())
        {
            QString str = txtInput.readLine();  //读取数据
            if(str.contains("/dev/")) {
                devpath_buadrate = str.split(" ");
                if(devpath_buadrate.size() >= 2) {
                    break;
                }
            }
        }
        file.close();
    }
    return devpath_buadrate;
}

