#ifndef ABOUT_H
#define ABOUT_H

#include <QWidget>
#include "ui_about.h"
#include <QSerialPort>
#include <QTimer>
#include "setthingspart/systemset/setthingspart.h"

class About : public QWidget
{
    Q_OBJECT

public:
    explicit About(QWidget *parent = nullptr);
    ~About();
    void setSN(const QString &);
    void setSysVersion(const QString &);
    void setAppVersion(const QString &);
    void setAllVersion(QString &SysVer, QString &AppVer, QString &faceVer);
    void setTemMesureVersion(const QString &version);
    void setTemServiceMesureVersion(const QString &version);
    void SetFaceVersion(const QString version);

public slots:
    void SetNFCVersionSlot(int version);
    
private slots:
    void SlotSendSerialData();

protected:
    void resizeEvent(QResizeEvent *);

protected slots:
    void SlotClickBack();
    void SlotReadSerialData();

signals:
    void signal_back_about();
    void IccidSLGNAL(QString);

private:
    Ui::About *ui;
    QSerialPort *fourG_serial;
    char fourGBO;
    QString currsrt;
    QTimer *itudetimer;
    QTimer *iccidtimer;
    char index4G;
    char itudeTime;
    void sendAtcmd(QString cmd);
    QStringList getUSBSerialPort(void);

};

#endif
