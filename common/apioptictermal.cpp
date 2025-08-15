#include "apioptictermal.h"

ApiOpticTermal::ApiOpticTermal(QObject *parent)
    : QObject(parent)
{
    m_manager = new QNetworkAccessManager(this);
//    this->authLogin();

    // первоначальная настройка стрима
//    this->setPseudoColol(PseudoColorWhite);
//    this->setCross(CrossOff);
//    this->setTime();
}



// --------------------------------------------------------------
// --- REQUEST --------------------------------------------------
// --------------------------------------------------------------

void ApiOpticTermal::request(QString params, int flag)
{
    // Создаем запрос
    QNetworkRequest request(QUrl(BASE_URL + params));
    QNetworkReply *reply = m_manager->get(request);   // GET-запрос

    // Обрабатываем ответы
    connect(reply, &QNetworkReply::finished, this, [this, params, reply, flag]() {
        if (reply->error() != QNetworkReply::NoError) {
            qDebug() << "---> ! Error response: " << reply->errorString() << reply->url();
        } else {
            QString response = QString::fromUtf8(reply->readAll());
            qDebug() << "---> Answer: " << response << reply->url();

            if (flag == FlagRequest::UpdateMetodata) {
                emit updateMetodata(response);
            }
            if (flag == FlagRequest::UpdateLaser) {
                emit updateLaser(response);
            }
        }
        reply->deleteLater(); // Завершаем запрос и удаляем объекты
    });
}





// --------------------------------------------------------------
// --------------------------------------------------------------

void ApiOpticTermal::authLogin(QString userName, QString password)
{
    QString params = "/webLogin/action=0/userName=" + userName + "/userPsw=" + password;
    this->request(params);
}



// --------------------------------------------------------------
// --- PTZ ------------------------------------------------------
// --------------------------------------------------------------

void ApiOpticTermal::getPtz()
{
    qDebug() << "getPtz...";
    QString params = "/ptz_value/action=0";
//    this->request(params, FlagRequest::UpdateMetodata);

    // Создаем запрос
    QNetworkRequest request(QUrl(BASE_URL + params));
    QNetworkReply *reply = m_manager->get(request);   // GET-запрос

    // Обрабатываем ответы
    connect(reply, &QNetworkReply::finished, this, [this, params, reply]() {
        if (reply->error() != QNetworkReply::NoError) {
            qDebug() << "---> ! Error response: " << reply->errorString() << reply->url();
        } else {
            QString response = QString::fromUtf8(reply->readAll());
            qDebug() << "---> Answer: " << response << reply->url();

            emit updateMetodata(response);

        }
        reply->deleteLater(); // Завершаем запрос и удаляем объекты
    });
}

void ApiOpticTermal::setPtz(int angelH, int angelV, int zoomOpticVal)
{
    QString params = "/ptz_value/action=1/channelNo=1/panVal=" + QString::number(angelH)
                    + "/tiltVal=" + QString::number(angelV)
                    + "/zoomVal=" + QString::number(zoomOpticVal);

    this->request(params);
}

void ApiOpticTermal::commandPtz(int channel, int command, int speed)
{
    QString params = "/camera_control/action=0/channelNo=" + QString::number(channel)
                    + "/command=" + QString::number(command)
                    + "/plateId=1/param=0/speed=" +  QString::number(speed * 8);

    this->request(params);
}





// --------------------------------------------------------------
// --- PRESET / CRUISE ------------------------------------------
// --------------------------------------------------------------

void ApiOpticTermal::setPresetPtz(int command, int presetNum)
{
    QString params = "/camera_control/action=0/channelNo=1/plateId=1/command=" + QString::number(command)
            + "/param=" + QString::number(presetNum) + "/speed=0";

    this->request(params);
}

void ApiOpticTermal::setPresetPoint(int command, int presetNum, QString presetName)
{
    QString params = "/preset_point";

    switch (command) {
    case PresetSet: {
        params = params + "/action=2/channelNo=1/plateId=1"
                        + "/presetNum=" + QString::number(presetNum)
                        + "/presetName=" + presetName
                        + "/isSet=1";
        break;
    }
    case PresetDelete: {
        params = params + "/action=2/channelNo=1/plateId=1"
                        + "/presetNum=" + QString::number(presetNum)
                        + "/presetName=" + presetName
                        + "/isSet=0";
        break;
    }
    case PresetClear: {
        params = params + "/action=4/channelNo=1/plateId=1";
        break;
    }
    // GET ALL PRESETS
    default: {
        params = params + "/action=0/channelNo=1/plateId=1";
    }
    }

    this->request(params);
}

void ApiOpticTermal::setCruise(int action, int cruiseIndex, QVector<QPair<int, int>> cruiseInfo)
{
    QString params = "/CruiseInfo/action=" + QString::number(action) + "/cruiseIndex=" + QString::number(cruiseIndex);

    if (action == CruiseSet) {
        params += "/cruiseInfo=";

        for (auto info : cruiseInfo) {
            params = params + QString::number(info.first) + "%7C30%7C" + QString::number(info.second) + ",";
        }
        if (!cruiseInfo.isEmpty()) params.chop(1); // удаляем последнию запятую
    }

    this->request(params);
}





// --------------------------------------------------------------
// --- LASER ----------------------------------------------------
// --------------------------------------------------------------

void ApiOpticTermal::setLaserAction(int action)
{
    QString params = "/LaserOnOff/action=" + QString::number(action);
    this->request(params, FlagRequest::UpdateLaser);
}

void ApiOpticTermal::laserFire()
{
    QString params = "/LRFOneCont/action=1";
    this->request(params);
}

void ApiOpticTermal::getLaserValue()
{
    QString params = "/LRFOneCont/action=3";
    this->request(params, FlagRequest::UpdateLaser);
}





// --------------------------------------------------------------
// --- SETTINGS -------------------------------------------------
// --------------------------------------------------------------

void ApiOpticTermal::setPseudoColol(int color)
{
    QString params = "/PseudoColor/action=" + QString::number(color);
    this->request(params);
}

void ApiOpticTermal::setWiper(int action)
{
    QString params = "/WiperOnOff/action=" + QString::number(action);
    this->request(params);
}

void ApiOpticTermal::setCross(int action)
{
    QString params = "/CrossCursor/action=" + QString::number(action);
    this->request(params);
}

void ApiOpticTermal::setTime(int timeZone)
{
    QString params = "/systemtime_set/action=1/lDateTime=" + QString::number(QDateTime::currentSecsSinceEpoch())
                    + "/timeZone=" + QString::number(timeZone)
                    + "/ntpenable=0/ntpip=129.6.15.28/ntpinterval=1";
    this->request(params);
}

void ApiOpticTermal::setPointNorth(int calibrationMode)
{
    QString params = "/PointNorth/action=1/calibrationMode=" + QString::number(calibrationMode);
    this->request(params);
}

void ApiOpticTermal::setCharacterOverlay(int channel, bool zoomOn)
{
    // пример запроса для оптики
//    http://192.168.1.77/OsdAreasCaption/action=1/channelNo=1/
//            area1_enable=0/area1_posX=60/area1_posY=250/area1_caption=ln01/
//            area2_enable=0/area2_posX=60/area2_posY=320/area2_caption=ln02/
//            area3_enable=0/area3_posX=60/area3_posY=390/area3_caption=ln03/
//            area4_enable=0/area4_posX=60/area4_posY=460/area4_caption=ln04/
//            CaptionContent=camera/CaptionX=60/CaptionY=64/
//            OsdEnable=0/TimeX=60/TimeY=135/TimeEnable=1/OsdSize=1/
//            CompassEnable=1/ShowZoomEnable=1/ShowPTEnable=1/ShowAlgoTypeEnable=1/yaw=1/LocalGPSEn=1


    // пример запроса для тепляка
//    http://192.168.1.77/OsdAreasCaption/action=1/channelNo=2/
//            area1_enable=0/area1_posX=30/area1_posY=220/area1_caption=ln01/
//            area2_enable=0/area2_posX=30/area2_posY=260/area2_caption=ln02/
//            area3_enable=0/area3_posX=30/area3_posY=300/area3_caption=ln03/
//            area4_enable=0/area4_posX=30/area4_posY=340/area4_caption=ln04/
//            CaptionContent=camera/CaptionX=30/CaptionY=55/
//            OsdEnable=0/TimeX=30/TimeY=110/TimeEnable=1/OsdSize=1/
//            CompassEnable=1/ShowZoomEnable=1/ShowPTEnable=1/ShowAlgoTypeEnable=0/yaw=0/LocalGPSEn=0


    QString params = "/OsdAreasCaption/action=1";

    switch (channel = 1) {
    case 1: {
        params = params + "/channelNo=1"
                + "/area1_enable=0/area1_posX=60/area1_posY=250/area1_caption=ln01"
                + "/area2_enable=0/area2_posX=60/area2_posY=320/area2_caption=ln02"
                + "/area3_enable=0/area3_posX=60/area3_posY=390/area3_caption=ln03"
                + "/area4_enable=0/area4_posX=60/area4_posY=460/area4_caption=ln04"
                + "/CaptionContent=camera/CaptionX=60/CaptionY=64"
                + "/OsdEnable=0/TimeX=60/TimeY=135/TimeEnable=1/OsdSize=1";
//                + "/CompassEnable=1/ShowZoomEnable=1/ShowPTEnable=1/ShowAlgoTypeEnable=1/yaw=1/LocalGPSEn=1";
        break;
    }
    case 2: {
        params = params + "/channelNo=2"
                + "/area1_enable=0/area1_posX=30/area1_posY=220/area1_caption=ln01"
                + "/area2_enable=0/area2_posX=30/area2_posY=260/area2_caption=ln02"
                + "/area3_enable=0/area3_posX=30/area3_posY=300/area3_caption=ln03"
                + "/area4_enable=0/area4_posX=30/area4_posY=340/area4_caption=ln04"
                + "/CaptionContent=camera/CaptionX=30/CaptionY=55"
                + "/OsdEnable=0/TimeX=30/TimeY=110/TimeEnable=1/OsdSize=1";
//                + "/CompassEnable=1/ShowZoomEnable=1/ShowPTEnable=1/ShowAlgoTypeEnable=0/yaw=0/LocalGPSEn=0";
        break;
    }
    }

    params += "/CompassEnable=0/ShowZoomEnable=" + QString(zoomOn ? "1" : "0") + "/ShowPTEnable=0/ShowAlgoTypeEnable=0/yaw=0/LocalGPSEn=0";

    this->request(params);
}


