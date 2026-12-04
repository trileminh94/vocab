QT += core gui quick quickcontrols2 testlib
CONFIG += c++17 testcase
TARGET = vocab_tests
TEMPLATE = app

INCLUDEPATH += ../src

HEADERS += ../src/store.h ../src/backend.h ../src/theme.h ../src/translator.h
SOURCES += vocab_tests.cpp ../src/store.cpp ../src/backend.cpp ../src/theme.cpp ../src/translator.cpp
