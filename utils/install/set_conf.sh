#!/bin/sh

echo "/usr/local/perspektivaarm/lib/" > /etc/ld.so.conf.d/perspektivaarm.conf
#echo "/usr/lib/x86_64-linux-gnu/" >> /etc/ld.so.conf.d/perspektivaarm.conf
#echo '/usr/lib/opencv4/' >> /etc/ld.so.conf.d/perspektivaarm.conf
#echo '/usr/local/opencv45/lib/' >> /etc/ld.so.conf.d/perspektivaarm.conf
ldconfig
