# MyOpenSpace - root qmake project  (https://github.com/arshc0der/MyOpenSpace)
# Requires Qt >= 6.5 with the Svg module and Qt private headers (qt6-base-private-dev on Debian/Ubuntu).
TEMPLATE = app
TARGET   = MyOpenSpace
QT      += core gui widgets concurrent svg gui-private
CONFIG  += c++17 warn_on
CONFIG  -= app_bundle

!versionAtLeast(QT_VERSION, 6.5.0): error("MyOpenSpace requires Qt 6.5 or newer (found $$QT_VERSION)")

INCLUDEPATH += $$PWD
msvc: QMAKE_CXXFLAGS += /utf-8

RESOURCES += resources/resources.qrc
    RC_ICONS = logo.ico

include(core/core.pri)
include(ui/ui.pri)
include(myword/myword.pri)
include(myexcel/myexcel.pri)
include(myppt/myppt.pri)

SOURCES += main.cpp
