QT += core network widgets serialport
# QT -= gui  # GUI enabled

CONFIG += c++17
# CONFIG -= app_bundle

TARGET = ChargerController
TEMPLATE = app

INCLUDEPATH += src

SOURCES += \
    src/main.cpp \
    src/can/CanManager.cpp \
    src/can/CanFrame.cpp \
    src/power/PowerModuleController.cpp \
    src/secc/SECCController.cpp \
    src/charger/ChargerStateMachine.cpp \
    src/gpio/RelayController.cpp \
    src/gpio/DigitalInputController.cpp \
    src/meter/PowerMeterController.cpp \
    src/ui/MainWindow.cpp \
    src/ui/UserWidget.cpp \
    src/ui/PasswordDialog.cpp

HEADERS += \
    src/can/CanManager.h \
    src/can/CanFrame.h \
    src/power/PowerModuleController.h \
    src/secc/SECCController.h \
    src/charger/ChargerStateMachine.h \
    src/gpio/RelayController.h \
    src/gpio/DigitalInputController.h \
    src/meter/PowerMeterController.h \
    src/common/Types.h \
    src/common/Logger.h \
    src/ui/MainWindow.h \
    src/ui/UserWidget.h \
    src/ui/PasswordDialog.h

RESOURCES += \
    resources/resources.qrc

# Linux SocketCAN support
unix:!macx {
    LIBS += -lpthread
}

# Default rules for deployment
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target
