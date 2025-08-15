
TEMPLATE = subdirs


SUBDIRS += \
    common \
    maket \
#    test

maket.depends = common


OTHER_FILES += \
    utils/build/* \
    utils/deps/* \
    utils/install/* \
    resources/qmlMap/* \
