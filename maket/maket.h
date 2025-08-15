#ifndef MAKET_H
#define MAKET_H

#include <QCoreApplication>
#include <QMainWindow>
#include <QDebug>
#include <QPushButton>
#include <QButtonGroup>
#include <QFuture>
#include <QtConcurrent/QtConcurrent>
#include <QFutureWatcher>
#include <QThread>


#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QJsonValue>

#include <cmath>

#include <QQuickWidget>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickItem>


#include <common/apioptictermal.h>
#include <common/streamwidget.h>
#include <common/laserdetect.h>
#include <common/topocalculation.h>


QT_BEGIN_NAMESPACE
namespace Ui { class Maket; }
QT_END_NAMESPACE

class Maket : public QMainWindow
{
    Q_OBJECT

public:
    Maket(QWidget *parent = nullptr);
    ~Maket();



private slots:
    void on_btn_countPointObject_clicked();
    void on_btn_setPointTn_clicked();
    void on_btn_setPointDevice_clicked();
    void on_doubleSpinBox_dirTurn_valueChanged(double arg1);
    void on_lineEdit_xTurnTemp_textChanged(const QString &arg1);
    void on_checkBox_getDirTurn_clicked(bool checked);
    void on_btn_cleanMap_clicked();



private:
    void setMetodata(QString dataResponce = "");

    void getPointStruct(int pointType);

    void connectPTZ();
    double convertAngle(double turnValue, int metodXY, int metodGetSet);

    void connectLaser();

    void saveInfoToFile(int pointType);

    void saveBothFrames(const QString& timestamp);
    void saveFrame(const QString& filename, cv::VideoCapture *m_capture);
    void connectToStream();

signals:
    void addMapPoint(double latitude, double longitude, const QString &color = "blue", double delta = -1);
    void cleanMapPoint();


private:
    Ui::Maket *ui;

    LaserDetect *laserDetect;
    bool laserActionStatus = false;
//    QString laserValue = "";

    // Переменные для стирима
    StreamWidget *streamOptic;
//    StreamWidget *streamTermal;

    const QString PATH_SAVE = "/home/installer/testData/OpticTermal/";
    const QString PATH_RTSP = "rtsp://admin:123456@192.168.1.77:554";
    const QString PATH_OPTIC = "/stream_chn0.h264";
    const QString PATH_TERMAL = "/stream_chn1.h264";


    ApiOpticTermal *apiSend;
    ApiOpticTermal *apiResponce;

    int speedValue = 5;
    double gradTurnNorth = 0;  // [0 360] истинный север
    double xTurnTemp = 0;
    double yTurn = 0;
    double zoomValue = 1;

    enum MainConstants {
        AngleX = 1,  // [0 360]
        AngleY = 2,  // [90 0] вниз и [360 270] вверх -> [-90 0][0 90]
        AngleGet = 3,
        AngleSet = 4,
    };


    cv::VideoCapture m_captureOptic, m_captureTermal;
    QMutex m_mutex;
    bool m_initialized = false;

    QSharedPointer<QQuickWidget> m_map;

    enum PointType {
        Object,
        Device,
        Tn,
    };

    QHash<PointType, QString> PointSuffix = {
        {PointType::Object, "Object"},
        {PointType::Device, "Device"},
        {PointType::Tn,     "Tn"}
    };

    arrow::topo::result_convertPoint *pointObject;
    arrow::topo::result_convertPoint *pointDevice;
    arrow::topo::result_convertPoint *pointTn;
};
#endif // MAKET_H
