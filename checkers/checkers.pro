QT       += core gui widgets
CONFIG   += c++17
TARGET    = Checkers
TEMPLATE  = app

SOURCES  += main.cpp \
            board.cpp \
            rules.cpp \
            ai.cpp \
            savemanager.cpp \
            gamecontroller.cpp \
            boardwidget.cpp \
            mainwindow.cpp

HEADERS  += types.h \
            board.h \
            rules.h \
            ai.h \
            savemanager.h \
            gamecontroller.h \
            boardwidget.h \
            mainwindow.h
