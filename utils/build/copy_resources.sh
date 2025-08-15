#!/bin/sh

RES_DIR="/usr/local/optic-termal-control/resources/"
mkdir -p "$RES_DIR"

cp -r ../../resources/* "$RES_DIR"

echo "Файлы успешно скопированы в $RES_DIR"
