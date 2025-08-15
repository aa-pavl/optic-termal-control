#include "laserdetect.h"

LaserDetect::LaserDetect()
{
    setlocale(LC_ALL, "C"); // необходимо для тессеракта
    tesseract = new tesseract::TessBaseAPI();
    if (tesseract->Init(nullptr, "eng")) {
        qDebug() << "Не удалось инициализировать Tesseract.";
        tesseractError = true;
    }

    pattern.setPattern("D(\\d{1,5}\\.\\d{2})m!");
}

LaserDetect::~LaserDetect()
{
    if (tesseract) {
        tesseract->End(); // Освобождаем память Tesseract
        delete tesseract;
        tesseract = nullptr;
    }
}

QString LaserDetect::detectText(cv::Mat mat)
{
    QString number = "-";

    if (tesseractError) return number;

    cv::Mat imageMat = prepareImage(mat);
    QString extractedText = tesseractRecognize(imageMat);

    // Ищем совпадение по шаблону
    QRegularExpressionMatch match = pattern.match(extractedText);
    if (match.hasMatch()) {
        number = match.captured(1);  // Извлекаем только цифры
    } else {
//        qDebug() << "Error: Не удалось распознать! " << extractedText;

        cv::Mat imageMat = prepareImage(mat, true);
        QString extractedText = tesseractRecognize(imageMat);

        // Ищем совпадение по шаблону
        QRegularExpressionMatch match = pattern.match(extractedText);
        if (match.hasMatch()) {
            number = match.captured(1);  // Извлекаем только цифры
        } else {
            qDebug() << "Error: Не удалось распознать! " << extractedText;
        }
    }

    return number;
}



cv::Mat LaserDetect::prepareImage(cv::Mat mat, bool isRed)
{
    // определаем зону интереса
    int w = 400, h = 50;
    int x = static_cast<int>(mat.cols / 2);
    int y = static_cast<int>(mat.rows - h);

    cv::Mat binaryImage;
    cv::Mat segment = mat(cv::Rect(x, y, w, h));

    if (!isRed) {
        // нормализуем сегмент
        cv::threshold(segment, binaryImage, 175, 255, cv::THRESH_BINARY);
    } else {
//        // Преобразуем изображение в HSV
//        cv::Mat hsv;
//        cv::cvtColor(segment, hsv, cv::COLOR_BGR2HSV);

//        // Определяем диапазоны красного цвета в HSV
//        cv::Scalar lower_red1(0, 100, 100);
//        cv::Scalar upper_red1(10, 255, 255);
//        cv::Scalar lower_red2(160, 100, 100);
//        cv::Scalar upper_red2(180, 255, 255);

//        // Создаём две маски для красного цвета
//        cv::Mat mask1, mask2, redMask;
//        cv::inRange(hsv, lower_red1, upper_red1, mask1);
//        cv::inRange(hsv, lower_red2, upper_red2, mask2);

//        // Объединяем две маски
//        cv::bitwise_or(mask1, mask2, redMask);
//        // Инвертируем маску (чтобы текст был черным на белом фоне)
//        cv::bitwise_not(redMask, binaryImage);

        cv::Mat hsv;
        cv::cvtColor(segment, hsv, cv::COLOR_BGR2HSV);

        cv::Scalar lower_red1(0, 100, 100), upper_red1(10, 255, 255);
        cv::Scalar lower_red2(160, 100, 100), upper_red2(180, 255, 255);

        cv::Mat mask1, mask2, redMask;
        cv::inRange(hsv, lower_red1, upper_red1, mask1);
        cv::inRange(hsv, lower_red2, upper_red2, mask2);
        cv::bitwise_or(mask1, mask2, redMask);

        // Улучшенная бинаризация
        cv::threshold(redMask, binaryImage, 50, 255, cv::THRESH_BINARY);
    }

    return binaryImage;
}


Pix* LaserDetect::matToPix(const cv::Mat& mat)
{
    Pix* pix = pixCreate(mat.cols, mat.rows, 1);
    for (int y = 0; y < mat.rows; ++y) {
        const uchar* matLine = mat.ptr(y);
        for (int x = 0; x < mat.cols; ++x) {
            pixSetPixel(pix, x, y, (matLine[x] > 0) ? 1 : 0);
        }
    }
//    // Использовать 8-битное изображение вместо 1-битного
//    Pix* pix = pixCreate(mat.cols, mat.rows, 8);

//    for(int y = 0; y < mat.rows; y++) {
//        for(int x = 0; x < mat.cols; x++) {
//            pixSetPixel(pix, x, y, mat.at<uchar>(y, x));
//        }
//    }
    return pix;
}



QString LaserDetect::tesseractRecognize(cv::Mat mat)
{
    Pix *pixImage = this->matToPix(mat);

    if (!pixImage) {
        qDebug() << "Ошибка: не удалось создать Pix из изображения!";
        return "";
    }

    // Устанавливаем конфигурацию Tesseract
    tesseract->SetImage(pixImage);
    tesseract->SetSourceResolution(300);

    QString result = QString::fromUtf8(tesseract->GetUTF8Text());

    pixDestroy(&pixImage); // Освобождаем память

    return result.trimmed();
}

