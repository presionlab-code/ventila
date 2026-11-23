QT += core gui quick quickcontrols2 testlib
CONFIG += c++17 testcase
TARGET = ventila_tests
TEMPLATE = app

INCLUDEPATH += ../src

HEADERS += ../src/backend.h ../src/config.h ../src/control.h ../src/sensores.h ../src/theme.h ../src/translator.h
SOURCES += ventila_tests.cpp ../src/backend.cpp ../src/config.cpp ../src/control.cpp ../src/sensores.cpp ../src/theme.cpp ../src/translator.cpp
