#-------------------------------------------------
#
# Project created by QtCreator 2020-10-29T12:09:58
#
#-------------------------------------------------

QT += widgets
TARGET = myemtest
TEMPLATE = app

#LIBS += -lrkfacial -lrga -lpthread -lIPCProtocol -eglfs

#INCLUDEPATH +=$$PWD main
HEADERS += \
	 $$PWD/mainwidget.h \
     $$PWD/imageviewlabel.h \
     $$PWD/callwidget.h \
     $$PWD/selectwidget.h \
     $$PWD/qtkeyboard.h \
     $$PWD/floorwidget.h \
     $$PWD/voipengine.h \
     $$PWD/voipenginec_api.h
		  
SOURCES += \
	$$PWD/main.cpp \
	$$PWD/mainwidget.cpp \
    $$PWD/imageviewlabel.cpp \
    $$PWD/callwidget.cpp \
    $$PWD/floorwidget.cpp \
    $$PWD/selectwidget.cpp \
    $$PWD/qtkeyboard.cpp \
    voipengine.cpp


FORMS += \
    $$PWD/view/callwidget.ui \
    $$PWD/view/selectwidget.ui \
    $$PWD/view/floorwidget.ui \
    $$PWD/view/qtkeyboard.ui
		
#RESOURCES += myemtest

RESOURCES += \
    $$PWD/res/Image.qrc	\
    $$PWD/res/qss/mainview.qss	

SUBDIRS += \
    myemtest.pro

#LIBS += -L$$PWD/lib/ -lvoipengine

INCLUDEPATH += $$PWD/.
DEPENDPATH += $$PWD/.
