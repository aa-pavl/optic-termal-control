
TEMPLATE = lib
TARGET   = common


SOURCES += \
    apioptictermal.cpp \
    laserdetect.cpp \
    streamwidget.cpp \
    topocalculation.cpp \

HEADERS += \
    apioptictermal.h \
    laserdetect.h \
    streamwidget.h \
    topocalculation.h \


include(../utils/build/project.pri)
include(../utils/deps/opencv.pri)
include(../utils/deps/other.pri)
include(../utils/build/lib.pri)
