#include "streamwidget.h"

StreamWidget::StreamWidget(QWidget *parent) :
    QWidget(parent),
    player(nullptr),
    m_video(nullptr),
    frameTimer(new QTimer(this))  // Таймер для обновления кадров
{
    m_video = new QVideoWidget(this);
//    ui->verticalLayout->addWidget(m_video);
    QVBoxLayout *layout = new QVBoxLayout(this);  // Используем вертикальный layout
    layout->addWidget(m_video);  // Добавляем QVideoWidget в layout

    player = new QMediaPlayer(this);
    player->setVideoOutput(m_video);

    this->paintCursor();
    this->setCursor(false);


    connect(frameTimer, &QTimer::timeout, this, &StreamWidget::updateFrame);
}

StreamWidget::~StreamWidget()
{
    // Освобождаем видеопоток
    if (cap.isOpened()) {
        cap.release();
    }
    player->stop();

    delete player;
    delete m_video;
}

QVideoWidget* StreamWidget::getStreamWidget() const {
    return m_video;
}

void StreamWidget::setStream(QString url)
{
    urlStr = url;

    cap.open(url.toStdString());

    if (!cap.isOpened()) {
        qDebug() << "Ошибка: не удалось подключиться к RTSP!";
        return;
    }

    cap.set(cv::CAP_PROP_BUFFERSIZE, 1); // Минимизируем задержку
    frameTimer->start(33); // Захват кадров каждые 33 мс (~30 FPS)

    player->setMedia(QUrl::fromUserInput(urlStr));
    player->play();

}



void StreamWidget::setCursor(bool isActive)
{
    cursorH->setVisible(isActive);
    cursorV->setVisible(isActive);
}

void StreamWidget::paintCursor()
{
    cursorH = new QLabel(this);
    cursorV = new QLabel(this);

    int penWidth = 1;

    cursorH->resize(sizeCursor, penWidth);
    cursorV->resize(penWidth, sizeCursor);

    // *** баг с отрисовкой, зато заливка работает
    cursorH->setStyleSheet("background: red;");
    cursorV->setStyleSheet("background: red;");
}

void StreamWidget::resizeEvent(QResizeEvent* event)
{
    cursorH->move(
                this->width()/2 - cursorH->width()/2,
                this->height()/2 - cursorH->height()/2
                );
    cursorV->move(
                this->width()/2 - cursorV->width()/2,
                this->height()/2 - cursorV->height()/2
                );

    QWidget::resizeEvent(event);
}



//void StreamWidget::getFrame(bool record)
//{
//    qDebug() << "2 @@@@@" << record;

//    if (record) {
//        if (!recordFlag) { // Если запись не идет, запускаем поток
//            recordFlag = true;
//            recordThread = std::thread(&StreamWidget::recordFrame, this);
//            std::cout << " Начало записи кадров..." << std::endl;
//        }
//    } else {
//        if (recordFlag) { // Если запись идет, останавливаем
//            recordFlag = false;
//            if (recordThread.joinable()) {
//                recordThread.join();
//            }
//            std::cout << " Запись остановлена." << std::endl;
//        }
//    }
//}


void StreamWidget::updateFrame()
{
    // Обновление кадра в currentFrame
    if (cap.isOpened()) {
        cap.grab();  // Берем последний доступный кадр
        cap.retrieve(currentFrame);
    }
}

cv::Mat StreamWidget::getMatFrame()
{
//    cv::Mat frame = {};
//    cv::VideoCapture cap(urlStr.toStdString());

//    if (!cap.isOpened()) {
//        std::cerr << "Ошибка: не удалось подключиться к RTSP!" << std::endl;

//    } else {

//        // Подождем немного, чтобы поток инициализировался
//        cap.set(cv::CAP_PROP_BUFFERSIZE, 1); // Очистка буфера (не все камеры поддерживают)
//        cv::waitKey(100); // Задержка для корректного захвата

//        // Захват одного кадра
//        cap.read(frame);

//        cap.release(); // Закрытие видеопотока
//    }

//    return frame;

    return currentFrame.clone(); // Клонируем, чтобы избежать конфликтов с OpenCV
}


//void StreamWidget::recordFrame()
//{
//   cv::Mat frame = {};
//   cv::VideoCapture cap(urlStr.toStdString());

//   if (!cap.isOpened()) {
//       std::cerr << "Ошибка: не удалось подключиться к RTSP!" << std::endl;
//       return;
//   }

//   // Создаем папку "frames", если ее нет
//   std::string save_path = "/home/installer/projects/perspectiva/stream/frames/";
////   if (!fs::exists(save_path)) {
////       fs::create_directory(save_path);
////   }

//   int frame_count = 0;
//   int save_every_n_frames = 30; // Сохранять каждый 30-й кадр (~1 раз в секунду при 30 FPS)

//   while (recordFlag) {
//       cap >> frame;
//       if (frame.empty()) break;

//       frame_count++;

//       // Сохраняем кадр только каждые N кадров
//       if (frame_count % save_every_n_frames == 0) {

////                           std::to_string(time(nullptr))
//           std::string filename = save_path + "frame_" + std::to_string(QDateTime::currentSecsSinceEpoch()) + ".jpg";
//           cv::imwrite(filename, frame);
//           std::cout << "Сохранен кадр: " << filename << std::endl;
//       }

////       // Отображаем поток
////       cv::imshow("RTSP Stream", frame);
////       if (cv::waitKey(1) == 27) break;  // Нажмите ESC для выхода
//   }

//   cap.release();
//   cv::destroyAllWindows();
//}
