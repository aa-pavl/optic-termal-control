#ifndef STREAMWIDGET_H
#define STREAMWIDGET_H

#include <QWidget>
#include <QVideoWidget>
#include <QMediaPlayer>
#include <QVBoxLayout>

#include <QDateTime>
#include <QTimer>

#include <QPainter>
#include <QPen>
#include <QBrush>
#include <QLabel>

#include <QResizeEvent>

#include <opencv2/opencv.hpp>

#include <iostream>
#include <filesystem>
#include <sys/stat.h>
#include <boost/filesystem.hpp>
#include <thread>


namespace fs = boost::filesystem;


class StreamWidget : public QWidget
{
    Q_OBJECT

public:
    explicit StreamWidget(QWidget *parent = nullptr);
    ~StreamWidget();

    QVideoWidget* getStreamWidget() const;
    void setStream(QString url);
    void setCursor(bool isActive);

//    void getFrame(bool record);

    cv::Mat getMatFrame();


private:
    void paintCursor();

//    void recordFrame();


protected:
    void resizeEvent(QResizeEvent* event);


private slots:
    void updateFrame();


private:
    QVideoWidget *m_video;
    QMediaPlayer *player;

    QString urlStr = "";
//    std::atomic<bool> recordFlag{false}; // Флаг записи
//    std::thread recordThread; // Поток записи

    QLabel *cursorH;
    QLabel *cursorV;
    int sizeCursor = 50;

    QTimer *frameTimer;
    cv::VideoCapture cap;
    cv::Mat currentFrame;
};

#endif // STREAMWIDGET_H
