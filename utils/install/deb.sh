#!/bin/bash
MAINTAINER="perspektivaarm"
ARCH=amd64
OS_VER=1.7
SECTION="utils"
DESC="perspektiva-makets"

rm -rf optic-termal-control-*.deb

# проверка аргумента входной строки
if [ -n "$1" ]
then
PATHM="$1"
else
PATHM='.'
fi

# зависимости проекта: find /usr/local/optic-termal-control/bin -type f -executable -exec ldd {} \;
#DEPS="libproj13, libprotobuf23"

REV=$(cd $PATHM && hg identify --num) # полчение номера версии
PAC_NAME=optic-termal-control
PAC_VER=1.0.0

echo Сборка пакета $PAC_NAME
echo Версия $PAC_VER
D_PATH=$PATHM/$PAC_NAME-$PAC_VER

echo -n Очистка директории сборки... 
rm -rf ./astra
echo \ OK
####################
####################
 
SRV_SOURCE=/usr/local/optic-termal-control
LIB_SOURCE=$SRV_SOURCE/lib
BIN_SOURCE=$SRV_SOURCE/bin
INC_SOURCE=$SRV_SOURCE/include

LIB=$D_PATH$LIB_SOURCE
BIN=$D_PATH$BIN_SOURCE
INC=$D_PATH$INC_SOURCE

CPR=$D_PATH/DEBIAN/copyright                  #Файл копирайт
CTR=$D_PATH/DEBIAN/control
POST=$D_PATH/DEBIAN/postinst
CONF=$D_PATH/DEBIAN/conffiles

log=$PWD/mk_optic-termal-control_deb.log

### СБОРКА ###

#####################################
echo -n "Очистка каталога сборки пакета..."
rm -rf $D_PATH 
rm -f $log
echo \ OK
#####################################

#####################################
echo -n "Создание структуры каталогов..." 
mkdir --parents --verbose $INC $LIB $BIN $D_PATH/DEBIAN>> $log
echo \ OK

####################################
echo -n 'Копирование файлов для сборки...'
cp -rpv $BIN_SOURCE $D_PATH$SRV_SOURCE >> $log
cp -rpv $LIB_SOURCE $D_PATH$SRV_SOURCE >> $log
cp -rpv $INC_SOURCE $D_PATH$SRV_SOURCE >> $log
echo \ OK
##################################

######### ПОДСЧЕТ РАЗМЕРА #########
function get_size()  # Параметр путь к папке для подсчета
{
    if (( $# != 1 )); then
        echo -1
        exit 1
    fi 
    echo $( du -d 0 $1 | sed  's/\t.*//' )
}

SIZE=$( get_size $D_PATH )echo "Размер пакета" $SIZE
###################################

##############################################
echo -n "Создание конфигурационного файла пакета..."
echo \
"Package: $PAC_NAME
Version: $PAC_VER
Maintainer: $MAINTAINER
Architecture: $ARCH
Astra-version: $OS_VER
Section: $SECTION
Description: $DESC
Installed-Size: $SIZE
#Depends: $DEPS
Replaces: optic-termal-control" >>$CTR
echo \ OK
##############################################

##############################################
echo -n "Создание файла постустановочного скрипта..."
echo \
"echo '/usr/local/optic-termal-control/lib/'>/etc/ld.so.conf.d/optic-termal-control.conf
ldconfig" >> $POST

chmod  0755 $POST
echo \ OK

###############################
echo -n "Создание файла копирайт..."
echo "Авторские права защищены. Да-да." >> $CPR
echo \ OK
###############################

echo "optic-termal-control ($PAC_VER) stable; urgency=medium#" >> $D_PATH/DEBIAN/changelog

#cd $D_PATH
#echo переход в папку $D_PATH
echo "Сборка пакета..."
fakeroot dpkg-deb --build $PAC_NAME-${PAC_VER}
echo "Сборка пакета... OK"

echo "Выполнено!"
