#include "nfcandopendoor.h"
#include "ui_nfcandopendoor.h"
#include "setting.h"

#include <iostream>
#include <QPainter>
#include <QStyleOption>
#include <QSlider>
#include <QDebug>
#include <QMessageBox>
#include "messagebox.h"

NFCandOpenDoor::NFCandOpenDoor(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::NFCandOpenDoor)
{
    ui->setupUi(this);
    setAttribute(Qt::WA_StyledBackground,true);
    setWindowFlags(Qt::FramelessWindowHint);
    this->hide();

    this->connect(ui->btn_back, SIGNAL(clicked()),this,SLOT(SlotClickBack()));

    connect(ui->pushButton, SIGNAL(clicked()), this, SLOT( checkoutSanSlot()));
    connect(ui->pushButton_2, SIGNAL(clicked()), this, SLOT( checkoutErSlot()));
    connect(ui->pushButton_3, SIGNAL(clicked()), this, SLOT( checkoutNfcSlot()));
    
    clearLineEdit();

    QFile file("/userdata/cfg/nfc.txt" );
	if(!file.exists())
	{
		qDebug()<<"file not exists";
		QString longlatitude = "sanheyi\r\n";
		// file.open( QIODevice::ReadWrite | QIODevice::Text );
		file.open( QIODevice::WriteOnly | QIODevice::Text );
		file.write(longlatitude.toUtf8());
		file.flush();
		file.close();
		system("sync");
		printf("[%s:%d]- --------- file not exists \n",__func__,__LINE__);

	}
	else{
		if(file.open(QIODevice::ReadWrite)){
        nfcconfsetting = file.readAll();
        file.close();
    	}
	}
    // 程序根据当前配置或环境选择创建者的类型
    if (nfcconfsetting.contains("icCard")) {
        ui->pushButton_3->setStyleSheet("color:blue;background: #46A3FF;");
    } else if (nfcconfsetting.contains("erheyi")) {
        ui->pushButton_2->setStyleSheet("color:blue;background: #46A3FF;");
    } else if (nfcconfsetting.contains("sanheyi")) {
        ui->pushButton->setStyleSheet("color:blue;background: #46A3FF;");
    }   
    
}

NFCandOpenDoor::~NFCandOpenDoor()
{
    delete ui;
}

void NFCandOpenDoor::clearLineEdit()
{
    ui->label_11->setText("");
    ui->label_12->setText("");
    ui->label_13->setText("");
    ui->label_15->setText("");
    ui->label_17->setText("");
    ui->label_28->setText("");
    ui->label_19->setText("");
    ui->label_21->setText("");
    ui->label_27->setText("");
    ui->label_23->setText("");
    ui->label_25->setText("");
    ui->lineEdit->setText("");
}

void NFCandOpenDoor::ReadSimCard(QJsonDocument doc)
{
    QJsonObject obj = doc.object();        //获取对象
    QJsonValue iccard = obj.value("iccard");    //ic+超级sim
    QJsonValue cpucard = obj.value("cpucard");  //cpu卡
    QJsonValue IDcard = obj.value("idcard");    //身份证
    QJsonValue qrutil = obj.value("qrutil");    //二维码
    int cardtype;   //1:ic卡  2:cpu  3:超级sim
    QString CardID;
    if(iccard.isObject())
    {
        QJsonObject subobj = iccard.toObject();
        CardID = subobj.value("cardNo").toString();
        if(!this->isHidden())
        {
            qlonglong  val = CardID.toLongLong(0, 16);
            ui->label_11->setText(CardID);
            ui->label_12->setText(CardID.setNum(val, 10));
        }
    }
    else if(cpucard.isObject())
    {
        QJsonObject subobj = cpucard.toObject();
        CardID = subobj.value("cardNo").toString();     //卡号
        cardtype = subobj.value("cardType").toInt();    //卡类型，一般为 2:cpu
        ui->label_13->setText(CardID);
    }
    else if(IDcard.isObject())
    {
        QJsonObject subobj = IDcard.toObject();
        QString name = subobj.value("name").toString();                 //姓名，eg:张三
        ui->label_15->setText(name);
        CardID = subobj.value("cardNo").toString();             //身份证号码
        ui->label_17->setText(CardID);
        QString sex = subobj.value("sexall").toString();        //性别
        ui->label_28->setText(sex);
        QString nation1 = subobj.value("nation1").toString();   //民族
        ui->label_19->setText(nation1);
        QString bir = subobj.value("bir").toString();           //生日，eg:19940823
        ui->label_21->setText(bir);
        QString add2all = subobj.value("add2all").toString();   //住址，XX路XX花园(楼盘)XX栋XX单元XX号
        QString add1all = subobj.value("add1all").toString();   //住址，XX省XX市XX区XX镇（街道）
        ui->label_27->setText(add1all+add2all);
        QString iss1 = subobj.value("iss1").toString();         //发证机关
        ui->label_23->setText(iss1);
        QString begins = subobj.value("begins").toString();     //有效期，eg:20180901--20230831
        ui->label_25->setText(begins);
    }
    else if(qrutil.isObject())
    {
        QJsonObject subobj = qrutil.toObject();
        QString qrcode = subobj.value("qrcode").toString();
        printf("[ %s %d ]----- qrcode : %s \n",__func__,__LINE__,qrcode.toStdString().data());
        ui->lineEdit->setText(qrcode);
    }




    qDebug()<<"NFCandOpenDoor::ReadSimCard";
}

void NFCandOpenDoor::SlotClickBack()
{

    clearLineEdit();

    this->hide();
    emit signal_back_nfcandopendoor();

}

void NFCandOpenDoor::checkoutSanSlot()
{
    MessageBox msg;
    QProcess *process = new QProcess();
    
    msg.setWindowTitle("切换模块");
    msg.setText("确定切换成三合一模块?");
    msg.addButton("确定",QMessageBox::YesRole);
    msg.addButton("取消",QMessageBox::NoRole);
    int result = msg.exec();
    switch(result)
    {
        case 0:
            QFile file("/userdata/cfg/nfc.txt" );
            if(file.remove())
            {
                qDebug() << "删除成功";
                printf("[%s:%d]- --------- delete success \n",__func__,__LINE__);
            }
            else
            {
                qDebug() << "删除失败";
                printf("[%s:%d]- --------- delete fail \n",__func__,__LINE__);
            }
            QString longlatitude = "sanheyi\r\n";
            if(!file.exists())
            {
                qDebug()<<"file not exists";
                // file.open( QIODevice::ReadWrite | QIODevice::Text );
                file.open( QIODevice::WriteOnly | QIODevice::Text );
                file.write(longlatitude.toUtf8());
                file.flush();
                file.close();
                system("sync");
                printf("[%s:%d]- --------- file not exists \n",__func__,__LINE__);

            }
            else{
                qDebug()<<"file is exists, file remove error";
                file.open( QIODevice::WriteOnly | QIODevice::Text );
                file.write(longlatitude.toUtf8());
                file.flush();
                file.close();
                system("sync");
                printf("[%s:%d]- --------- file is exists, file remove error \n",__func__,__LINE__);
            }
            system("reboot -f");

            break;
        case 1:

            break;
        default: break;
    }
}

void NFCandOpenDoor::checkoutErSlot()
{
    MessageBox msg;
    QProcess *process = new QProcess();
    
    msg.setWindowTitle("切换模块");
    msg.setText("确定切换成二合一模块?");
    msg.addButton("确定",QMessageBox::YesRole);
    msg.addButton("取消",QMessageBox::NoRole);
    int result = msg.exec();
    switch(result)
    {
        case 0:
            QFile file("/userdata/cfg/nfc.txt" );
            if(file.remove())
            {
                qDebug() << "删除成功";
                printf("[%s:%d]- --------- delete success \n",__func__,__LINE__);
            }
            else
            {
                qDebug() << "删除失败";
                printf("[%s:%d]- --------- delete fail \n",__func__,__LINE__);
            }
            QString longlatitude = "erheyi\r\n";
            if(!file.exists())
            {
                qDebug()<<"file not exists";
                // file.open( QIODevice::ReadWrite | QIODevice::Text );
                file.open( QIODevice::WriteOnly | QIODevice::Text );
                file.write(longlatitude.toUtf8());
                file.flush();
                file.close();
                system("sync");
                printf("[%s:%d]- --------- file not exists \n",__func__,__LINE__);

            }
            else{
                qDebug()<<"file is exists, file remove error";
                file.open( QIODevice::WriteOnly | QIODevice::Text );
                file.write(longlatitude.toUtf8());
                file.flush();
                file.close();
                system("sync");
                printf("[%s:%d]- --------- file is exists, file remove error \n",__func__,__LINE__);
            }
            system("reboot -f");

            break;
        case 1:

            break;
        default: break;
    }
}

void NFCandOpenDoor::checkoutNfcSlot()
{
    MessageBox msg;
    QProcess *process = new QProcess();
    
    msg.setWindowTitle("切换模块");
    msg.setText("确定切换成NFC模块?");
    msg.addButton("确定",QMessageBox::YesRole);
    msg.addButton("取消",QMessageBox::NoRole);
    int result = msg.exec();
    switch(result)
    {
        case 0:
            QFile file("/userdata/cfg/nfc.txt" );
            if(file.remove())
            {
                qDebug() << "删除成功";
                printf("[%s:%d]- --------- delete success \n",__func__,__LINE__);
            }
            else
            {
                qDebug() << "删除失败";
                printf("[%s:%d]- --------- delete fail \n",__func__,__LINE__);
            }
            QString longlatitude = "icCard\r\n";
            if(!file.exists())
            {
                qDebug()<<"file not exists";
                // file.open( QIODevice::ReadWrite | QIODevice::Text );
                file.open( QIODevice::WriteOnly | QIODevice::Text );
                file.write(longlatitude.toUtf8());
                file.flush();
                file.close();
                system("sync");
                printf("[%s:%d]- --------- file not exists \n",__func__,__LINE__);

            }
            else{
                qDebug()<<"file is exists, file remove error";
                file.open( QIODevice::WriteOnly | QIODevice::Text );
                file.write(longlatitude.toUtf8());
                file.flush();
                file.close();
                system("sync");
                printf("[%s:%d]- --------- file is exists, file remove error \n",__func__,__LINE__);
            }
            system("reboot -f");

            break;
        case 1:

            break;
        default: break;
    }
}