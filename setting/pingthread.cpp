#include "pingthread.h"
#include <QDebug>

#define BAIDU       "www.baidu.com"
#define BAIDU_IP    "220.181.38.148"

#define TENCENT     "www.tencent.com"
#define TENCENT_IP  "183.216.179.94"

#define NETEASE     "www.163.com"
#define NETEASE_IP  "36.156.46.12"

PingThread::PingThread()
{
    is_running = false;
    ping_index = 0;
    cmd = QString("");
    net_list.clear();
    net_list << BAIDU << BAIDU_IP << TENCENT << TENCENT_IP << NETEASE << NETEASE_IP;
    this->setObjectName("ping_thread");
}

PingThread::~PingThread()
{
    if(this->isRunning())
    {
        this->quit();
    }
}

void PingThread::run()
{
    QString result("");
    bool name_ok = false;
    //已通过setThread设置cmd
    if(!cmd.isEmpty()){     
        result = getCmdResult(cmd.toStdString());
    }
    //无cmd，自动ping net_list中的网站
    else{
        for(int i=0; i<net_list.size(); i++){
            ping_index = (ping_index+1) % net_list.size();
            
            cmd = QString("ping -I %1 %2 -c %3").arg(curInterface).arg(net_list.at(ping_index)).arg(5);   //百度IP       
            result = getCmdResult(cmd.toStdString());
            
            if(result.contains("ttl=") || result.contains("TTL=")){
                qDebug() << "ping" << net_list.at(ping_index) << "ok";
                if(net_list.at(ping_index).contains("www.")){
                    name_ok = true;
                }
                if(name_ok == true){
                    break;
                }
            }
            else if(net_list.at(ping_index).contains("www.")){
                qDebug() << "ping" << net_list.at(ping_index) << "fail";
            }
            result.clear();
        }
        if(name_ok != true){        //3个域名都ping不通
            result = QString("ping name fail!");
        }   
    }
    
    cmd.clear();
    is_running = false;
    emit SigPingFinished(curInterface, result);
}

bool PingThread::setThread(QString interface, QString address, int count)
{
    if(is_running)
        return false;
    curInterface.clear();
    curInterface = interface;
    if(!address.isEmpty()){
        cmd.clear();
        cmd = QString("ping -I %1 %2 -c %3").arg(interface).arg(address).arg(count);
    }
    is_running = true;

    return true;
}

QString PingThread::getCmdResult(const std::string &strCmd)
{
    char buf[10240] = {0};
    FILE *pf = NULL;

    if((pf = popen(strCmd.c_str(), "r")) == NULL)
    {
        return "";
    }

    std::string strResult;
    while(fgets(buf, sizeof buf, pf))
    {
        strResult += buf;
    }

    pclose(pf);

    unsigned int iSize =  strResult.size();
    if(iSize > 0 && strResult[iSize - 1] == '\n')  // linux
    {
        strResult = strResult.substr(0, iSize - 1);
    }

	QString qstrResult = QString::fromStdString(strResult);

    return qstrResult;
}
