#include <QObject>
#include <QTextCodec>
#include <QtWidgets>
#include <QSplashScreen>   
#include "mainwidget.h"

#include <iostream>
#include <QDebug>
#include <QtMessageHandler>
#include <QFile>
#include <QDir>
#include <thread>
#include <QDateTime>
#include "minidump.h"

using namespace std;


//写入信息到文件
void WriteLog(QString str, QString LogType)
{

    QString fileFolder="/userdata/Log";
    QDir dir(fileFolder);
    if(!dir.exists())
    {
        dir.mkpath(fileFolder);
    }
    //QString filePath=QString("%1/%2.log").arg(fileFolder).arg(LogType);
    QString filePath=fileFolder+"/faceapp_"+QDateTime::currentDateTime().toString("yyyyMMdd")+".log";
    QString strToWrite=QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss.zzz");
    strToWrite.append(QString("：%1").arg(str));
    QFile file(filePath);
    file.open(QIODevice::WriteOnly | QIODevice::Append);
	
	//qDebug()<<"file size:="<<file.size();
    int filesizeMB=file.size()/1024/1024;
	
    QTextStream text_stream(&file);
    //text_stream <<strToWrite<<"\r\n";
	text_stream <<strToWrite<<"\r\n";
    file.flush();
    file.close();
	
/*    if(filesizeMB>=30){
       qDebug()<<"file size>30M"<<filesizeMB;
       QString cmdline1="tail -n 30000 "+filePath+" > tmp.log && mv -f tmp.log "+filePath;
       system(cmdline1.toLatin1());

       qDebug()<<cmdline1<<endl;
    }
*/	  
    //打印到控制台
    //std::cout << strToWrite.toLocal8Bit().constData() << std::endl;
}
//注册函数
void myMessageOutput(QtMsgType type, const QMessageLogContext &context, const QString &msg)
{
    QString txtMessage = "";
    QString messageType = "";
    switch (type)    {
    case QtDebugMsg:    //调试信息提示
        messageType = "Debug";
        //txtMessage = QString("Debug: %1 (%2:%3, %4)\n").arg(msg).arg(context.file).arg(QString::number(context.line)).arg(context.function);
		txtMessage = QString("Debug: %1 \n").arg(msg);
        break;
    case QtInfoMsg:
        messageType = "Info";
        //txtMessage = QString("Warning: %1 (%2:%3, %4)\n").arg(msg).arg(context.file).arg(QString::number(context.line)).arg(context.function);
        txtMessage = QString("Debug: %1 \n").arg(msg);
		break;
    case QtWarningMsg:    //一般的warning提示
        messageType = "Waring";
        //txtMessage = QString("Warning: %1 (%2:%3, %4)\n").arg(msg).arg(context.file).arg(QString::number(context.line)).arg(context.function);
        txtMessage = QString("Debug: %1 \n").arg(msg);
		break;
    case QtCriticalMsg:    //严重错误提示
        messageType = "Critical";
        txtMessage = QString("Critical: %1 (%2:%3, %4)\n").arg(msg).arg(context.file).arg(QString::number(context.line)).arg(context.function);
		//PostErrorMessage(txtMessage,messageType);
        break;
    case QtFatalMsg:    //致命错误提示
        messageType = "Fatal";
        txtMessage = QString("Fatal: %1 (%2:%3, %4)\n").arg(msg).arg(context.file).arg(QString::number(context.line)).arg(context.function);        
		abort();
    }
    WriteLog(txtMessage, messageType);
}


int main(int argc, char *argv[]) {
    QApplication app(argc, argv);

    QString lock_file_path = QDir::temp().absoluteFilePath("/userdata/SingleAppTest.lock");
    QLockFile lockFile(lock_file_path);
    bool isLock = lockFile.isLocked();
    if (!lockFile.tryLock(5000))                 //若上个应用还未退出，等待5s
    {
        qDebug() << "GdydSmartAccessControl application is already running.";        
        return 1;
    }

    QCoreApplication::setApplicationName("GdydSmartAccessControl");

    QCoreApplication::setOrganizationName("1.0.4");
    QCoreApplication::setApplicationVersion("202204");
	
	const char* directory = "/userdata/Log" ; // 保存dmp文件的目录路径
    minidump::CrashHandler::init(directory, [](void*, const char* path) {
        if (path) {
         // path 即生成的dmp文件路径
            const QString breakPadDmpfile="/userdata/Log/"+QDateTime::currentDateTime().toString("yyyyMMdd_hhmmsszzz")+".dmp";
      //重命名生成的coredump文件
            QFile::rename(QString(path), breakPadDmpfile);
        }
    });  	
	
	//注册监听级别函数 add by luyq
    //qInstallMessageHandler(myMessageOutput);
    
    // 设置编码方式，解决中文乱码问题
    QTextCodec::setCodecForLocale(QTextCodec::codecForName("utf-8"));
	
   // QLoggingCategory::defaultCategory()->setEnabled(QtDebugMsg, false);

    qDebug() << "-----------------------------------Boot up now";

    //加载并显示启动画面
    QSplashScreen splash(QPixmap("/userdata/Image/bg.jpg"));
	splash.setFont(QFont("microsoft yahei", 20, QFont::Bold));
    splash.setDisabled(true); //禁用用户的输入事件响应
    splash.show();
    splash.showMessage(QString("应用启动中....\nV%1 @%2").arg(QCoreApplication::organizationName(), QCoreApplication::applicationVersion()),
                       Qt::AlignVCenter|Qt::AlignHCenter|Qt::AlignBottom,Qt::black);

	MainWidget w;
    splash.showMessage(QString("加载数据中....\nV%1 @%2").arg(QCoreApplication::organizationName(), QCoreApplication::applicationVersion()),
                       Qt::AlignVCenter|Qt::AlignHCenter|Qt::AlignBottom,Qt::black);
    QRect screenGeometry = QApplication::desktop()->screenGeometry();
    w.setFixedSize(screenGeometry.width(),screenGeometry.height() );
    w.setGeometry( 0, 0, screenGeometry.width(),screenGeometry.height() );
	w.show();
    splash.finish(&w);
    return QGuiApplication::exec();
}
