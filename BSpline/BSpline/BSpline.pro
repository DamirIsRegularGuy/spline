#-------------------------------------------------
#
# Project created by QtCreator 2017-04-04T15:11:45
#
#-------------------------------------------------

QT       += core gui

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

TARGET = BSpline
TEMPLATE = app


SOURCES += main.cpp \
        mainwindow.cpp drawarea.cpp \
        r2geom.cpp gauss.cpp \
        cyclicmatrix.cpp cyclicimpl.cpp \
        bcontour.cpp

HEADERS  += mainwindow.h drawarea.h r2geom.h pi.h gauss.h \
        cyclicmatrix.h bcontour.h

FORMS    += mainwindow.ui

CONFIG(release, debug|release): DEFINES += NDEBUG
