QT       += core gui widgets multimedia multimediawidgets printsupport quick quickwidgets
CONFIG   += c++11


# --- Пути к модулям проекта ---
PATH_MAKETS = /usr/local/optic-termal-control
export(PATH_MAKETS)


# --- Пути к временным файлам ---
BUILD_DIR = /tmp/build_optic-termal-control/$$TARGET

MOC_DIR     = $$BUILD_DIR/.moc
RCC_DIR     = $$BUILD_DIR/.rcc
OBJECTS_DIR = $$BUILD_DIR/.obj
UI_DIR      = $$BUILD_DIR/.ui
QRC_DIR     = $$BUILD_DIR/.qrc


# --- Создание директорий перед сборкой (опционально) ---
QMAKE_EXTRA_TARGETS += create_dirs
create_dirs.commands = mkdir -p $$BUILD_DIR/.{moc,obj,ui,rcc,qrc}

PRE_TARGETDEPS += force_create_dirs
force_create_dirs.depends = create_dirs
QMAKE_EXTRA_TARGETS += force_create_dirs


# --- Для проверки ---
message("BUILD_DIR:   $$BUILD_DIR")

