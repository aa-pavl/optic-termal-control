
TEMPLATE = app
TARGET   = maket


SOURCES += \
    main.cpp \
    maket.cpp \

HEADERS += \
    maket.h

FORMS += \
    maket.ui


include(../utils/build/project.pri)

INCLUDEPATH += $$PATH_MAKETS/include
LIBS += -L$$PATH_MAKETS/lib/ \
    -lcommon \

include(../utils/deps/opencv.pri)
include(../utils/deps/other.pri)
include(../utils/build/bin.pri)
