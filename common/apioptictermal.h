#ifndef APIOPTICTERMAL_H
#define APIOPTICTERMAL_H

#include <QObject>
#include <QDebug>

#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QUrl>
#include <QHttpMultiPart>


class ApiOpticTermal : public QObject
{
    Q_OBJECT

public:
    explicit ApiOpticTermal(QObject *parent = nullptr);

    // --- ptz
    void getPtz();
    void setPtz(int angelH, int angelV, int zoomOpticVal);
    void commandPtz(int channel, int command, int speed);

    // --- preset / cruise
    void setPresetPtz(int command, int presetNum);
    void setPresetPoint(int command = 0, int presetNum = -1, QString presetName = "");
    void setCruise(int action, int cruiseIndex, QVector<QPair<int, int>> cruiseInfo = {});

    // --- лазер
    void getLaserValue();
    void setLaserAction(int action);
    void laserFire();

    // --- настройки
    void setPseudoColol(int color);
    void setWiper(int action);
    void setCross(int action);
    void setTime(int timeZone = 3);
    void setPointNorth(int calibrationMode);
    void setCharacterOverlay(int channel, bool zoomOn);  // натсройка отображения на стриме


private:
    // --- auth
    void authLogin(QString userName = "admin", QString password = "1ede86d491d577869b0c65051f69129a");
    void request(QString urlStr, int flag = -1);

    enum FlagRequest {
        // update Metods
        UpdateMetodata,
        UpdateLaser,
        StopPtz
    };


signals:
    void updateMetodata(const QString &dataRespnse);
    void updateLaser(const QString &dataRespnse);


//private slots:


public:
    enum Const {
        // номера каналов устровства
        ChannelOptic =  1,
        ChannelTermal = 2,

        // ptz command
        PtzUp =    1,     // поворот
        PtzDown =  2,
        PtzLeft =  3,
        PtzRight = 4,
        PtzZoomPlus =  5, // Зум
        PtzZoomMinus = 6,
        PtzStop = 7,      // стоп

        // нет реализации в api, при команде переедается единая скорость
//        PtzSpeedPan =  12, // горизонтальная
//        PtzSpeedTilt = 13, // вертикальная

        PtzFocusPlus =  14,    // Фокус
        PtzFocusMinus = 15,
        PtzApertureMinus = 16, // Апертура (только для оптики)
        PtzAperturePlus =  17,
        PtzLeftUp =    18,     // Поворот (диагональ)
        PtzLeftDown =  19,
        PtzRightUp =   20,
        PtzRightDown = 21,

        // -----------------------------
        // preset command (ptz command)
        PresetGoTo =   8,
        PresetSet =    9,
        PresetDelete = 10,
        PresetClear =  11,

        // -----------------------------
        // cruise action
        CruiseGet =   0, // get info presets cruise (*** ошибка, запрос не доступен)
        CruiseSet =   1, // set presets cruise
        CruiseStart = 2, // start
        CruiseStop =  3, // stop

        // -----------------------------
        // pseudo colol
        PseudoColorWhite = 0,
        PseudoColorBlack = 1,
        // (*** есть и другие, но для другого запроса)
//        ThermColorWhiteHot = 1,
//        ThermColorBlackHot = 2,
//        ThermColorRainBow = 3,
//        ThermColorTricolor = 4,
//        ThermColorBlueRedYellow = 5,
//        ThermColorBluePurpleRed = 6,
//        ThermColorBlueGreenRed = 8,
//        ThermColorGrayRed = 9,
//        ThermColorBlueOrange = 11,
//        ThermColorBlueRed = 15,
//        ThermColorGradualRed = 16,
//        ThermColorGradualGreen = 17,
//        ThermColorGradualBlue = 18,

        // -----------------------------
        // laser action
        LaserOn =   1,
        LaserOff =  2,
        LaserAuto = 3,

        // -----------------------------
        // wiper action
        WiperOn = 1,
        WiperOff = 2,
        WiperAuto = 3,

        // -----------------------------
        // cross action
        CrossOff = 0,
        CrossOn =  1,

        // -----------------------------
        // calibrationMode
        PointNorthHandle = 1,
        PointNorthAuto =   2,
    };


private:
    const QString BASE_URL = "http://192.168.1.77";
    QNetworkAccessManager *m_manager = nullptr;
};


#endif // APIOPTICTERMAL_H
