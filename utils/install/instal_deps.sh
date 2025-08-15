#!/bin/bash
# Скрипт установки зависимостей для perspektivaarm

set -e  # Прерывать при ошибках

echo "Обновление списка пакетов..."
sudo apt-get update

echo "Установка основных зависимостей..."
sudo apt-get install -y \
    libopencv4.2-java \
    tesseract-ocr \
    qt5-default \
    libqt5multimedia5-plugins \
    libqt5quickcontrols2-5 \
    libqt5svg5 \
    libboost-all-dev \
    libgdcm3.0 \
    gstreamer1.0-plugins-good \
    gstreamer1.0-plugins-bad \
    gstreamer1.0-plugins-ugly \
    gstreamer1.0-libav \
    libavcodec-dev \
    libavformat-dev \
    libswscale-dev \
    libgtk-3-dev \
    libprotobuf-dev \
    libleptonica-dev \
    libharfbuzz-dev \
    libicu-dev \
    libx264-dev \
    libx265-dev \
    libvpx-dev \
    libva-dev \
    libgnutls28-dev \
    libpulse-dev \
    libatk1.0-dev \
    libcairo2-dev \
    libgdk-pixbuf2.0-dev \
    libpango1.0-dev \
    libfontconfig1-dev \
    libfreetype6-dev \
    libx11-dev \
    libwayland-dev \
    libjson-c-dev \
    libxml2-dev \
    libtiff-dev \
    libgeos-dev \
    libproj-dev \
    libpq-dev \
    libspatialite-dev \
    libcurl4-gnutls-dev \
    libfyba-dev \
    libgdal-dev \
    libhdf5-dev \
    libnetcdf-dev \
    libxerces-c-dev \
    libssl-dev \
    libsqlite3-dev \
    libsndfile-dev \
    libboost-all-dev
#sudo apt-get install -y \
#    libqt5core5a \
#    libqt5gui5 \
#    libqt5widgets5 \
#    libqt5network5 \
#    libqt5multimedia5 \
#    libqt5multimediawidgets5 \
#    libqt5qml5 \
#    libqt5quick5 \
#    libqt5quickwidgets5 \
#    libopencv-core4.2 \
#    libopencv-imgproc4.2 \
#    libopencv-imgcodecs4.2 \
#    libopencv-videoio4.2 \
#    libopencv-highgui4.2 \
#    libopencv-dnn4.2 \
#    libopencv-calib3d4.2 \
#    libopencv-features2d4.2 \
#    libopencv-objdetect4.2 \
#    libopencv-ml4.2 \
#    libopencv-flann4.2 \
#    libopencv-photo4.2 \
#    libopencv-video4.2 \
#    libopencv-stitching4.2 \
#    libproj13 \
#    libprotobuf23 \
#    liblept5 \
#    libtesseract4 \
#    libboost-system1.67.0 \
#    libboost-filesystem1.67.0 \
#    libgdal20 \
#    libarmadillo9 \
#    libtbb2 \
#    libgl1 \
#    libglu1-mesa \
#    libpulse0 \
#    libavcodec58 \
#    libavformat58 \
#    libswscale5 \
#    libavutil56 \
#    libgstreamer1.0-0 \
#    libgstreamer-plugins-base1.0-0 \
#    libdc1394-25 \
#    libgtk-3-0 \
#    libx11-6 \
#    libxext6 \
#    libxtst6 \
#    libxi6 \
#    libsm6 \
#    libice6 \
#    libfontconfig1 \
#    libfreetype6 \
#    libpng16-16 \
#    libjpeg62-turbo \
#    libtiff5 \
#    libwebp6 \
#    libharfbuzz0b \
#    libsqlite3-0 \
#    libssl1.1 \
#    libsystemd0 \
#    libudev1 \
#    libpam0g \
#    libgfortran5 \
#    libquadmath0

echo "Проверка установленных зависимостей..."
for lib in libqt5core5a libopencv-core4.2 libproj13 libprotobuf23; do
    if ! dpkg -l | grep -q $lib; then
        echo "Ошибка: $lib не установлен!"
        exit 1
    fi
done

echo "Все зависимости успешно установлены!"
