
# Настройка реапозиториев

deb ftp://192.168.1.188/smolensk/1.7_x86-64/repository-base/ 1.7_x86-64 main contrib non-free
deb ftp://192.168.1.188/smolensk/1.7_x86-64/repository-extended/ 1.7_x86-64 main contrib non-free
deb ftp://192.168.1.188/smolensk/1.7_x86-64/repository-main/ 1.7_x86-64 main contrib non-free
deb ftp://192.168.1.188/smolensk/1.7_x86-64/repository-update/ 1.7_x86-64 non-free contrib main

deb ftp://192.168.1.188/smolensk/main-17/ 1.7_x86-64 non-free contrib main
deb ftp://192.168.1.188/smolensk/dev-17/ 1.7_x86-64 non-free contrib main
deb https://download.astralinux.ru/astra/stable/1.7_x86-64/repository-base/ 1.7_x86-64 non-free contrib main
deb https://download.astralinux.ru/astra/stable/1.7_x86-64/repository-extended/ 1.7_x86-64 non-free contrib main



# Конфликты OpenCV:

# Все установленные пакеты
sudo apt list --installed | grep -i opencv

# Удаление локальных opencv
sudo apt-get purge -y \
    opencv-dev \
    opencv-libs \
    opencv-licenses \
    opencv-scripts

# Очистка оставшихся зависимостей
sudo apt-get autoremove -y
sudo apt-get clean


# Проверка
sudo apt list --installed | grep -i opencv
