#-------------------------------------------------
#
# Project created by QtCreator 2021-01-16T14:47:57
#
#-------------------------------------------------

QT       += core gui

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

TARGET = setting
TEMPLATE = app

# The following define makes your compiler emit warnings if you use
# any feature of Qt which has been marked as deprecated (the exact warnings
# depend on your compiler). Please consult the documentation of the
# deprecated API in order to know how to port your code away from it.
DEFINES += QT_DEPRECATED_WARNINGS

# You can also make your code fail to compile if you use deprecated APIs.
# In order to do so, uncomment the following line.
# You can also select to disable deprecated APIs only up to a certain version of Qt.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

CONFIG += c++11

SOURCES += \
    admindebug.cpp \
    passingcondition.cpp \
    qtkeyboard.cpp \
    about.cpp \
    network.cpp \
    faceparam.cpp \
    displaysetting.cpp \
    setting.cpp \
    switchbutton.cpp \
    networkinfo.cpp \
    pingtest.cpp \
    pingthread.cpp \
    settingsqlite.cpp \
    messagebox.cpp \
    temmesure.cpp \
    relaymanage.cpp \
    nfcandopendoor.cpp \
    wgmanage.cpp \
    rs485manage.cpp \
    nfcandopendoor.cpp

HEADERS += \
    admindebug.h \
    passingcondition.h \
    qtkeyboard.h \
    about.h \
    network.h \
    dbserver.h \
    netserver.h \
    faceparam.h \
    displaysetting.h \
    setting.h \
    switchbutton.h \
    networkinfo.h \
    pingtest.h \
    pingthread.h \
    settingsqlite.h \
    messagebox.h \
    temmesure.h \
    nfcandopendoor.h \
    relaymanage.h\
        network_clib/ppp.h \
    wgmanage.h \
    rs485manage.h \
    nfcandopendoor.h

FORMS += \
    admindebug.ui \
    passingcondition.ui \
    qtkeyboard.ui \
    about.ui \
    network.ui \
    faceparam.ui \
    display.ui \
    Setting.ui \
    networkinfo.ui \
    pingtest.ui \
    temmesure.ui \
    relaymanage.ui\
    nfcandopendoor.ui \
    wgmanage.ui \
    rs485manage.ui \
    nfcandopendoor.ui

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target

LIBS += -L$${PWD} -lIPCProtocol \
		-L$${PWD}/network_clib -lnetwork_c

