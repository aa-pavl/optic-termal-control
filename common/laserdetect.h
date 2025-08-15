#ifndef LASERDETECT_H
#define LASERDETECT_H

#include <QObject>
#include <QDebug>
#include <QRegularExpression>

#include <tesseract/baseapi.h>
#include <leptonica/allheaders.h>

#include <locale.h>
#include <cstdlib>

#include <opencv2/opencv.hpp>
#include <opencv2/imgproc.hpp>

class LaserDetect
{
public:
    LaserDetect();
    ~LaserDetect();

    QString detectText(cv::Mat imageMat);

private:
    cv::Mat prepareImage(cv::Mat mat, bool isRed = false);
    Pix* matToPix(const cv::Mat& mat);
    QString tesseractRecognize(cv::Mat mat);


public:
    tesseract::TessBaseAPI *tesseract;
    bool tesseractError = false;
    QRegularExpression pattern;
};

#endif // LASERDETECT_H
