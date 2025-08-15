#include "maket.h"

#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    Maket w;
    w.showMaximized();
    return a.exec();
}
