QT       += core gui sql widgets

TARGET   = ClinicSystem
TEMPLATE = app
CONFIG   += c++11

DEFINES += QT_DEPRECATED_WARNINGS

SOURCES += \
    main.cpp \
    database.cpp \
    loginwindow.cpp \
    mainwindow.cpp \
    patientdialog.cpp

HEADERS += \
    database.h \
    loginwindow.h \
    mainwindow.h \
    patientdialog.h

FORMS += \
    loginwindow.ui \
    mainwindow.ui
