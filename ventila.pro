QT += core gui qml quick quickcontrols2

CONFIG += c++17 release
TARGET = ventila
TEMPLATE = app

HEADERS += \
    src/backend.h \
    src/config.h \
    src/control.h \
    src/sensores.h \
    src/theme.h \
    src/translator.h

SOURCES += \
    src/main.cpp \
    src/backend.cpp \
    src/config.cpp \
    src/control.cpp \
    src/sensores.cpp \
    src/theme.cpp \
    src/translator.cpp

RESOURCES += src/resources.qrc
