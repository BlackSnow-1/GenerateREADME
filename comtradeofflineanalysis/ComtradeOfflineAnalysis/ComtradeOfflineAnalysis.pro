#-------------------------------------------------
#
# Project created by QtCreator 2022-07-07T13:37:32
#
#-------------------------------------------------

QT       += core gui  sql widgets network websockets printsupport

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

TARGET = ComtradeOfflineAnalysis
TEMPLATE = app
#TRANSLATIONS = ZH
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
DEFINES += QCUSTOMPLOT_USE_OPENGL
win32:QMAKE_CXXFLAGS += /bigobj
SOURCES += \
    Config/configmodel.cpp \
    Config/recordmanagerdialog.cpp \
    ConfigWidgets/busconfigdialog.cpp \
    ConfigWidgets/busvoltagegroupwidget.cpp \
    ConfigWidgets/configmainwindow.cpp \
    ConfigWidgets/currentanalogconfigwidget.cpp \
    ConfigWidgets/currentmoduleconfigwidget.cpp \
    ConfigWidgets/digitalchannelconfigwidget.cpp \
    ConfigWidgets/digitalmoduleconfigwidget.cpp \
    ConfigWidgets/exciterprotectionwidget.cpp \
    ConfigWidgets/excitervconfigdialog.cpp \
    ConfigWidgets/generatorconfigdialog.cpp \
    ConfigWidgets/generatorprotectionwidget.cpp \
    ConfigWidgets/lineconfigdialog.cpp \
    ConfigWidgets/linecurrentgroupwidget.cpp \
    ConfigWidgets/primarycomponentwidget.cpp \
    ConfigWidgets/GlobalSignals.cpp \
    ConfigWidgets/createbackupdialog.cpp \
    ConfigWidgets/backupsettingsdialog.cpp \
    ConfigWidgets/versionmanagerdialog.cpp \
    ConfigWidgets/systemconfigwidget.cpp \
    ConfigWidgets/transformerconfigdialog.cpp \
    ConfigWidgets/transformerprotectionwidget.cpp \
    ConfigWidgets/voltageanalogconfigwidget.cpp \
    ConfigWidgets/voltagemoduleconfigwidget.cpp \
    Database/databasemanager.cpp \
    Database/JudgmentNotificationManager.cpp \
    Delegate/Delegate.cpp \
    Dialog/aboutdialog.cpp \
    Dialog/channelacsetdlg.cpp \
    Dialog/channeldsetdlg.cpp \
    Dialog/choosechnshowdlg.cpp \
    Dialog/dcvirtualwavedlg.cpp \
    Dialog/deltavirtualwavedlg.cpp \
    Dialog/hachart.cpp \
    Dialog/hadlg.cpp \
    Dialog/harmonicvirtualwavedlg.cpp \
    Dialog/hasinglechndlg.cpp \
    Dialog/impedancechart.cpp \
    Dialog/impedancedlg.cpp \
    Dialog/impedanceselchn1dlg.cpp \
    Dialog/impedanceselchn2dlg.cpp \
    Dialog/labelinfodlg.cpp \
    Dialog/myprogessbardlg.cpp \
    Dialog/sequencedlg.cpp \
    Dialog/sequenceselchndlg.cpp \
    Dialog/setlabeldlg.cpp \
    Dialog/softsettingdlg.cpp \
    Dialog/statuseventlistdlg.cpp \
    Dialog/statusitem.cpp \
    Dialog/useralgorithmdlg.cpp \
    Dialog/vectorchart.cpp \
    Dialog/vectordlg.cpp \
    Dialog/vectorselchndlg.cpp \
    WebsocketManager/debugmanagerdialog.cpp \
    WebsocketManager/qcustomplot.cpp \
    WebsocketManager/websocketmanager.cpp \
    lib/calc.cpp \
        main.cpp \
        mainwindow.cpp \
    drawdefinition.cpp \
    readcomtrade.cpp \
    realtimemonitor.cpp \
    wavewidget.cpp \
    waveinfowidget.cpp \
    filewindow.cpp

HEADERS += \
    Config/configmodel.h \
    Config/recordmanagerdialog.h \
    ConfigWidgets/busconfigdialog.h \
    ConfigWidgets/busvoltagegroupwidget.h \
    ConfigWidgets/configmainwindow.h \
    ConfigWidgets/kafkamodulecsvimporthelper.h \
    ConfigWidgets/currentanalogconfigwidget.h \
    ConfigWidgets/currentmoduleconfigwidget.h \
    ConfigWidgets/digitalchannelconfigwidget.h \
    ConfigWidgets/digitalmoduleconfigwidget.h \
    ConfigWidgets/exciterprotectionwidget.h \
    ConfigWidgets/excitervconfigdialog.h \
    ConfigWidgets/generatorconfigdialog.h \
    ConfigWidgets/generatorprotectionwidget.h \
    ConfigWidgets/lineconfigdialog.h \
    ConfigWidgets/linecurrentgroupwidget.h \
    ConfigWidgets/primarycomponentwidget.h \
    ConfigWidgets/GlobalSignals.h \
    ConfigWidgets/createbackupdialog.h \
    ConfigWidgets/backupsettingsdialog.h \
    ConfigWidgets/versionmanagerdialog.h \
    ConfigWidgets/systemconfigwidget.h \
    ConfigWidgets/transformerconfigdialog.h \
    ConfigWidgets/transformerprotectionwidget.h \
    ConfigWidgets/voltageanalogconfigwidget.h \
    ConfigWidgets/voltagemoduleconfigwidget.h \
    Database/databasemanager.h \
    Database/JudgmentNotificationManager.h \
    Delegate/delegate.h \
    Dialog/aboutdialog.h \
    Dialog/channelacsetdlg.h \
    Dialog/channeldsetdlg.h \
    Dialog/choosechnshowdlg.h \
    Dialog/dcvirtualwavedlg.h \
    Dialog/deltavirtualwavedlg.h \
    Dialog/hachart.h \
    Dialog/hadlg.h \
    Dialog/harmonicvirtualwavedlg.h \
    Dialog/hasinglechndlg.h \
    Dialog/impedancechart.h \
    Dialog/impedancedlg.h \
    Dialog/impedanceselchn1dlg.h \
    Dialog/impedanceselchn2dlg.h \
    Dialog/labelinfodlg.h \
    Dialog/myprogessbardlg.h \
    Dialog/sequencedlg.h \
    Dialog/sequenceselchndlg.h \
    Dialog/setlabeldlg.h \
    Dialog/softsettingdlg.h \
    Dialog/statuseventlistdlg.h \
    Dialog/statusitem.h \
    Dialog/useralgorithmdlg.h \
    Dialog/vectorchart.h \
    Dialog/vectordlg.h \
    Dialog/vectorselchndlg.h \
    WebsocketManager/debugmanagerdialog.h \
    WebsocketManager/qcustomplot.h \
    WebsocketManager/websocketmanager.h \
    lib/calc.h \
    lib/exprtk.hpp \
        mainwindow.h \
    DrawDefinition.h \
    globaldefinition.h \
    mainwindow.h \
    readcomtrade.h \
    realtimemonitor.h \
    wavewidget.h \
    waveinfowidget.h \
    filewindow.h \
    lib/fftw3.h

FORMS += \
        Dialog/aboutdialog.ui \
        mainwindow.ui

# Default rules for deployment.
#DESTDIR = $$PWD/../binaries/$$DESTINATION_PATH
#OBJECTS_DIR = $$PWD/build/$$DESTINATION_PATH/.obj
#MOC_DIR = $$PWD/build/$$DESTINATION_PATH/.moc
#RCC_DIR = $$PWD/build/$$DESTINATION_PATH/.qrc
#UI_DIR = $$PWD/build/$$DESTINATION_PATH/.ui

qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += targets

unix:!macx|win32: LIBS += -L$$PWD/lib/ -lfftw3

INCLUDEPATH += $$PWD/.
DEPENDPATH += $$PWD/.

win32:!win32-g++: PRE_TARGETDEPS += $$PWD/lib/fftw3.lib
else:unix:!macx|win32-g++: PRE_TARGETDEPS += $$PWD/lib/libfftw3.a

DISTFILES += \
    AppIcon.rc
RC_FILE = AppIcon.rc
RESOURCES += \
    res.qrc
