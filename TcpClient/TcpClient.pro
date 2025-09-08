QT       += core gui network

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++17

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

SOURCES += \
    dealfile.cpp \
    friend.cpp \
    main.cpp \
    onlineuser.cpp \
    openwidget.cpp \
    privatechatwid.cpp \
    protocol.cpp \
    sharefile.cpp \
    tcpclient.cpp

HEADERS += \
    dealfile.h \
    friend.h \
    onlineuser.h \
    openwidget.h \
    privatechatwid.h \
    protocol.h \
    sharefile.h \
    tcpclient.h

FORMS += \
    onlineuser.ui \
    privatechatwid.ui \
    tcpclient.ui

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target

RESOURCES += \
    FileType.qrc \
    config.qrc
