#include "maket.h"
#include "ui_maket.h"

Maket::Maket(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::Maket)
{
    ui->setupUi(this);

//    m_manager = new QNetworkAccessManager(this);
    connectToStream();

    // Cоздаем указатель на точки
    pointObject = new arrow::topo::result_convertPoint();
    pointDevice = new arrow::topo::result_convertPoint();
    pointTn     = new arrow::topo::result_convertPoint();

    // Подключаем api устройства
    this->connectPTZ();

    // подключаем детектор текста
    this->connectLaser();

    // Cоздание виджета для карты
    {
        m_map = QSharedPointer<QQuickWidget>(new QQuickWidget());
        m_map->setResizeMode(QQuickWidget::SizeRootObjectToView);
        m_map->engine()->addImportPath("/usr/local/perspektivaarm/");
        m_map->rootContext()->setContextProperty("maket", this);
        m_map->setSource(QUrl("/usr/local/optic-termal-control/resources/qmlMap/map.qml"));

        ui->frame_map->layout()->addWidget(m_map.data());
    }

    // Подгружаем стримы
    {
        streamOptic = new StreamWidget();
        streamOptic->setStream(PATH_RTSP + PATH_OPTIC);
        ui->frame_optic->layout()->addWidget(streamOptic->getStreamWidget());

//        streamTermal = new StreamWidget();
//        streamTermal->setStream(PATH_RTSP + PATH_TERMAL);
//        ui->frame_termal->layout()->addWidget(streamTermal->getStreamWidget());
    }
}

Maket::~Maket()
{
    delete laserDetect;
    delete streamOptic;
    delete ui;
}



void Maket::getPointStruct(int pointType)
{
    // Получаем значения из формы
    QString suffix = PointSuffix.value(static_cast<PointType>(pointType));
    QLineEdit* editX = ui->frame_control->findChild<QLineEdit*>("lineEdit_x" + suffix);
    QLineEdit* editY = ui->frame_control->findChild<QLineEdit*>("lineEdit_y" + suffix);
    QLineEdit* editH = ui->frame_control->findChild<QLineEdit*>("lineEdit_h" + suffix);

    // Сохраняем гео.координаты
    arrow::topo::result_convertPoint* point = new arrow::topo::result_convertPoint();
    point->lat_wsg = editX ? editX->text().toDouble() : 0.0;
    point->lon_wsg = editY ? editY->text().toDouble() : 0.0;
    point->h_wsg   = editH ? editH->text().toDouble() : 0.0;


    // Получаем СК42 координаты
    arrow::topo::result_convertPoint* skPoint = new arrow::topo::result_convertPoint(
        arrow::topo::convertWsgToSk(point->lat_wsg, point->lon_wsg, point->h_wsg));
    if(!skPoint->_isCalculate) {
        qDebug() << "  Error calculation! Error: " << skPoint->_errorString;
        return;
    }

    // Сохраняем СК42 координаты
    switch (static_cast<PointType>(pointType)) {
    case PointType::Object:
        pointObject = skPoint;
        break;
    case PointType::Device:
        pointDevice = skPoint;
        break;
    case PointType::Tn:
        pointTn = skPoint;
        break;
    default:
        qWarning() << "Unhandled point type:" << pointType;
        break;
    }
}

void Maket::setMetodata(QString dataResponce)
{
    if (dataResponce != "") {
        QJsonDocument doc = QJsonDocument::fromJson(dataResponce.toUtf8());
        qDebug() << "updateMetodata: " << dataResponce;

        if (doc.isObject()) {
            QJsonObject jsonObj = doc.object();

            // значения в градусах
            xTurnTemp = jsonObj.value("panVal").toInt() / 100.0;
            yTurn     = jsonObj.value("tiltVal").toInt() / 100.0;
            zoomValue = jsonObj.value("zoomVal").toInt() / 100.0;

//            this->saveInfoToFile(PointType::Device);
        } else {
            qDebug() << Q_FUNC_INFO << "!!! Error: Invalid JSON format." << dataResponce;
        }
    }

    // учитываем попроавку на истинный север
    ui->lineEdit_xTurnTemp->setText(QString::number(convertAngle(xTurnTemp, AngleX, AngleGet), 'f', 2));
    ui->lineEdit_yTurn->setText(QString::number(convertAngle(yTurn, AngleY, AngleGet), 'f', 2));
    ui->lineEdit_zoomOptic->setText(QString::number(zoomValue, 'f', 2));
}


void Maket::saveInfoToFile(int pointType)
{
    QString time = QDateTime::currentDateTime().toString("yyyyMMdd_hhmmss_zzz");

    this->connectToStream();
    this->saveBothFrames(time);

    // Создаем JSON объект для сохранения
    QJsonObject saveData;
    {
        saveData["dateTime"]      = time;
        saveData["devicePointX"]  = ui->lineEdit_xDevice->text().toDouble();
        saveData["devicePointY"]  = ui->lineEdit_yDevice->text().toDouble();
        saveData["devicePointH"]  = ui->lineEdit_hDevice->text().toDouble();

        saveData["deviceTurnDir"]  = ui->doubleSpinBox_dirTurn->text().toDouble();
        saveData["deviceTurnXDir"] = ui->lineEdit_xTurn->text().toDouble();
        saveData["deviceTurnX"] = ui->lineEdit_xTurnTemp->text().toDouble();
        saveData["deviceTurnY"] = ui->lineEdit_yTurn->text().toDouble();
        saveData["zoomValueOptic"] = ui->lineEdit_zoomOptic->text().toDouble();

        if (pointType == PointType::Object) {
            saveData["objectLaser"] = ui->lineEdit_laser->text().toDouble();
            saveData["objectPointX"]  = ui->lineEdit_xObject->text().toDouble();
            saveData["objectPointY"]  = ui->lineEdit_yObject->text().toDouble();
            saveData["objectPointH"]  = ui->lineEdit_hObject->text().toDouble();
        }
    }

    // Создаем файл
    QString filename = PATH_SAVE + time + ".json";
    // Сохраняем в файл
    QFile file(filename);
    if (file.open(QIODevice::WriteOnly)) {
        file.write(QJsonDocument(saveData).toJson());
        file.close();
        qDebug() << "Data saved to JSON file:" << filename;
    } else {
        qDebug() << "Failed to open file for writing:" << filename;
    }
}

void Maket::connectToStream()
{
    QMutexLocker locker(&m_mutex);

    // Закрываем существующие соединения
    if(m_captureOptic.isOpened()) m_captureOptic.release();
    if(m_captureTermal.isOpened()) m_captureTermal.release();

    // Настройки для уменьшения задержки
    int apiPreference = cv::CAP_FFMPEG;

    // Открываем оптический поток
    m_captureOptic.open((PATH_RTSP + PATH_OPTIC).toStdString(), apiPreference);
    if(!m_captureOptic.isOpened()) {
        qCritical() << "Failed to open optic stream";
        return;
    }
    m_captureOptic.set(cv::CAP_PROP_BUFFERSIZE, 1);
    m_captureOptic.set(cv::CAP_PROP_FPS, 30);
    m_captureOptic.set(cv::CAP_PROP_POS_FRAMES, 0); // Сброс кадра

    // Открываем тепловой поток
    m_captureTermal.open((PATH_RTSP + PATH_TERMAL).toStdString(), apiPreference);
    if(!m_captureTermal.isOpened()) {
        qCritical() << "Failed to open termal stream";
        m_captureOptic.release();
        return;
    }
    m_captureTermal.set(cv::CAP_PROP_BUFFERSIZE, 1);
    m_captureTermal.set(cv::CAP_PROP_FPS, 30);
    m_captureTermal.set(cv::CAP_PROP_POS_FRAMES, 0); // Сброс кадра

    m_initialized = true;
    qDebug() << "Both streams connected successfully";
}

void Maket::saveBothFrames(const QString& timestamp)
{
    QMutexLocker locker(&m_mutex);

    if (!m_initialized) {
        qWarning() << "Cannot save - streams not initialized";
        return;
    }

    // Подготовка путей для сохранения
    QString opticPath = QDir(PATH_SAVE).filePath(timestamp + "_optic.jpg");
    QString termalPath = QDir(PATH_SAVE).filePath(timestamp + "_termal.jpg");
    QDir().mkpath(PATH_SAVE);

    // Очистка буфера
    for (int i = 0; i < 5; ++i) { // Пропускаем 5 кадров для очистки буфера
        m_captureOptic.grab();
        m_captureTermal.grab();
    }

    // Захват кадров с проверкой
    cv::Mat opticFrame, termalFrame;
    bool opticSuccess = m_captureOptic.grab() && m_captureOptic.retrieve(opticFrame) && !opticFrame.empty();
    bool termalSuccess = m_captureTermal.grab() && m_captureTermal.retrieve(termalFrame) && !termalFrame.empty();

    if (!opticSuccess || !termalSuccess) {
        qWarning() << "Failed to capture frames. Optic success:" << opticSuccess << "Termal success:" << termalSuccess;
        return;
    }

    // Сохранение кадров
    if (opticSuccess) {
        if (!cv::imwrite(opticPath.toStdString(), opticFrame)) {
            qWarning() << "Failed to write optic frame to" << opticPath;
        } else {
            qDebug() << "Optic frame saved:" << opticPath;
        }
    } else {
        qWarning() << "Failed to capture optic frame";
    }

    if (termalSuccess) {
        if (!cv::imwrite(termalPath.toStdString(), termalFrame)) {
            qWarning() << "Failed to write termal frame to" << termalPath;
        } else {
            qDebug() << "Termal frame saved:" << termalPath;
        }
    } else {
        qWarning() << "Failed to capture termal frame";
    }
}


void Maket::connectPTZ()
{
    apiSend = new ApiOpticTermal();
    apiResponce = new ApiOpticTermal();

    // --------------------------------------------------------------
    // запрос на обновление методанных
    connect(apiSend, &ApiOpticTermal::updateMetodata, this, [this](QString dataRespnse) {
        this->setMetodata(dataRespnse);
    });
    connect(apiResponce, &ApiOpticTermal::updateMetodata, this, [this](QString dataRespnse) {
        this->setMetodata(dataRespnse);
    });
    apiResponce->getPtz();


    // --------------------------------------------------------------
    // запрос установку до заданых значений

    connect(ui->btn_goToN, &QPushButton::clicked, this, [=]() {
        double angleHcur = 0; //ui->lineEdit_angleH->text().toDouble();
        angleHcur = convertAngle(angleHcur, AngleX, AngleSet);
        if (angleHcur > 360 || angleHcur < 0) {
            qDebug() << Q_FUNC_INFO << "!!! Error: angleH" << angleHcur;
            return;
        }

        double angleVcur = 0; //ui->lineEdit_angleV->text().toDouble();
        angleVcur = convertAngle(angleVcur, AngleY, AngleSet);// пересчет в [90 0] [360 270]
        if (angleVcur < 0 || (angleVcur > 90 && angleVcur < 270) || angleVcur > 360) {
            qDebug() << Q_FUNC_INFO << "!!! Error: angleV" << angleVcur;
            return;
        };

        double zoomOpticVal = 1;//ui->lineEdit_zoomOptic->text().toDouble();
        if (zoomOpticVal < 1 || zoomOpticVal > 3) {
            qDebug() << Q_FUNC_INFO << "!!! Error: zoomOpticVal" << zoomOpticVal;
            return;
        };
        apiSend->setPtz(angleHcur * 100, angleVcur * 100, zoomOpticVal * 100);
        apiResponce->getPtz();
    });



    // --------------------------------------------------------------
    // выбор скорости

    connect(ui->spinBox_speed, QOverload<int>::of(&QSpinBox::valueChanged), this, [&](int value){
        speedValue = value;
    });
    ui->spinBox_speed->setValue(speedValue);


    // --------------------------------------------------------------
    // PTZ команды

    QMap<QToolButton*, int> ptzCommands = {
        // команды на поворот (канал не важен)
        {ui->btn_ptzUp,    ApiOpticTermal::Const::PtzUp},
        {ui->btn_ptzDown,  ApiOpticTermal::Const::PtzDown},
        {ui->btn_ptzLeft,  ApiOpticTermal::Const::PtzLeft},
        {ui->btn_ptzRight, ApiOpticTermal::Const::PtzRight},
        // команды на поворот, диагональ (канал не важен)
        {ui->btn_ptzLeftUp,    ApiOpticTermal::Const::PtzLeftUp},
        {ui->btn_ptzLeftDown,  ApiOpticTermal::Const::PtzLeftDown},
        {ui->btn_ptzRightUp,   ApiOpticTermal::Const::PtzRightUp},
        {ui->btn_ptzRightDown, ApiOpticTermal::Const::PtzRightDown},
        // зум (1ххх - отпика, 2ххх - тепляк)
        {ui->btn_ptzZoomPlus,  ApiOpticTermal::Const::PtzZoomPlus},
        {ui->btn_ptzZoomMinus, ApiOpticTermal::Const::PtzZoomMinus},
        // фокус (1ххх - отпика, 2ххх - тепляк)
        {ui->btn_ptzFocusPlus,  ApiOpticTermal::Const::PtzFocusPlus},
        {ui->btn_ptzFocusMinus, ApiOpticTermal::Const::PtzFocusMinus},
        // апертура (только для оптики)
//        {ui->btn_ptzAperturaMinus, api->ChannelOptic * 1000 + api->PtzApertureMinus},
//        {ui->btn_ptzAperturaPlus,  api->ChannelOptic * 1000 + api->PtzAperturePlus},
    };

    for (auto it = ptzCommands.begin(); it != ptzCommands.end(); ++it) {
        QToolButton* button = it.key();
        int command = it.value();
        int channel = ApiOpticTermal::Const::ChannelOptic;
        int cmdInt = command % 1000;

        // зажали кнопку
        connect(button, &QPushButton::pressed, this, [=]() {
            qDebug() << "Command:" << cmdInt;
            apiSend->commandPtz(channel, cmdInt, speedValue);
        });
        // отпустили кнопку
        connect(button, &QPushButton::released, this, [=]() {
            qDebug() << "Command:" << "STOP";
            apiSend->commandPtz(channel, ApiOpticTermal::Const::PtzStop, speedValue);
            qDebug() << "Command: update" ;
            apiResponce->getPtz();
//            QTimer::singleShot(50, this, [this]() {  // Ждём 200 мс
//                apiResponce->getPtz();
//            });

//            this->updateLaser();
        });
    }

    connect(ui->btn_getXY, &QPushButton::clicked, this, [this]() {
        qDebug() << "Command: btn_getXY" ;
        apiSend->getPtz();
//        this->saveInfoToFile(PointType::Device);
    });
}

double Maket::convertAngle(double turnValue, int metodXY, int metodGetSet)
{
    double newTurn = 0.0;
    bool isGet = metodGetSet == AngleGet;

    if (metodXY == AngleX) {
        newTurn = fmod((turnValue + (isGet ? 360 - gradTurnNorth  // пересчет под отображение с учетом angleNorth
                                           : gradTurnNorth        // пересчет в реальный угол поворота устройства
                         )), 360);
    }

    if (metodXY == AngleY) {
        newTurn = isGet ? (turnValue < 180 ? -turnValue : 360 - turnValue)  // пересчет в [-90 0] [0 90]
                        : (turnValue < 0 ? -turnValue : 360 - turnValue) ;  // пересчет в [90 0] [360 270]
    }

    return newTurn;
}

void Maket::connectLaser()
{
    laserDetect = new LaserDetect();


    connect(ui->btn_laserDetect, &QPushButton::clicked, this, [this]() {
//        if (laserActionStatus) {
            cv::Mat frame = streamOptic->getMatFrame();
            if (frame.empty()) {
                qDebug() << Q_FUNC_INFO << "Error: get frame from stream";
                return;
            }
            QString laserValue = laserDetect->detectText(frame);
            qDebug() << "laserValue: " << laserValue;
            ui->lineEdit_laser->setText(laserValue);
//        }
    });


    connect(ui->checkBox_cursor, &QCheckBox::clicked, this, [this](bool isChecked) {
        streamOptic->setCursor(isChecked);//
//        streamTermal->setCursor(isChecked);
        ui->checkBox_laser->setEnabled(isChecked);
//        ui->lineEdit_laser->setEnabled(isChecked);
    });

    connect(ui->checkBox_laser, &QCheckBox::clicked, this, [this](bool checked) {
        if (laserActionStatus != checked) {
            laserActionStatus = !laserActionStatus;
            int laserActionValue = laserActionStatus ? apiSend->LaserOn : apiSend->LaserOff;
            qDebug() << Q_FUNC_INFO << "laserAction: " << laserActionValue;
            apiSend->setLaserAction(laserActionValue);
        }
        ui->btn_laserFire->setEnabled(checked);
        ui->btn_laserGetValue->setEnabled(checked);
    });

    connect(ui->btn_laserFire, &QPushButton::clicked, this, [this]() {
        if (laserActionStatus) {
            apiSend->laserFire();

            // Добавляем задержку перед вызовом клика
            QTimer::singleShot(100, this, [this]() {
                ui->btn_laserGetValue->click();
                ui->btn_laserDetect->click();
//                emit  ui->btn_laserGetValue->click();
//                emit  ui->btn_laserDetect->click();
            });
        }
    });

    connect(ui->btn_laserGetValue, &QPushButton::clicked, this, [this]() {
        if (laserActionStatus) {
            apiSend->getLaserValue();
        }
    });

    connect(apiSend, &ApiOpticTermal::updateLaser, this, [this](QString dataRespnse) {
        qDebug() << "updateLaser: " << dataRespnse;

        QJsonDocument doc = QJsonDocument::fromJson(dataRespnse.toUtf8());
        if (doc.isObject()) {
            QJsonObject jsonObj = doc.object();

            // значения в градусах
            double laserVal = jsonObj.value("panVal").toInt() / 100.0;
            ui->lineEdit_laser->setText(QString::number(laserVal, 'f', 2));

        } else {
            qDebug() << Q_FUNC_INFO << "!!! Error: Invalid JSON format." << dataRespnse;
        }
    });
}



// --------------------------------------------------------------
// установка точек
// --------------------------------------------------------------

void Maket::on_btn_setPointDevice_clicked()
{
    this->getPointStruct(PointType::Device);
    emit addMapPoint(pointDevice->lat_wsg, pointDevice->lon_wsg, "blue");
}

void Maket::on_btn_setPointTn_clicked()
{
    // Устанавливаем координаты точки
    this->getPointStruct(PointType::Tn);
    emit addMapPoint(pointTn->lat_wsg, pointTn->lon_wsg, "green");

    // Обратная геодезическая задача (получаем координаты дальность и углы OX, OY)
    qDebug() << "--> Обратная геодезическая задача: определяем дальность и углы ...";
    arrow::topo::point_polar res = arrow::topo::ogz(
        arrow::topo::point(pointDevice->sk42._x, pointDevice->sk42._y, pointDevice->sk42._h),
        arrow::topo::point(pointTn->sk42._x,     pointTn->sk42._y,     pointTn->sk42._h)
    );

    qDebug() << res._angle;
    // Переводим дир.угол в рад
    double radTurn = arrow::topo::convertAlidadUnitsToRad(res._angle);

    // Устанавливаем полученные значения
    ui->doubleSpinBox_dirTurn->setValue(radTurn * (180.0 / M_PI));
    ui->lineEdit_laser->setText(QString::number(res._distance_topo));
//    ui->lineEdit_e->setText(QString::number(res._e));
}

void Maket::on_btn_countPointObject_clicked()
{
    // Получаем значения настроек устройства
    double distance = ui->lineEdit_laser->text().toDouble();
    double xTurn = ui->lineEdit_xTurn->text().toDouble();
    double yTurn = ui->lineEdit_yTurn->text().toDouble();

    arrow::topo::point_polar polar;
    polar._distance_topo = distance ? distance : 0.0;

    // Пересчет из рад в дир.углы
    polar._angle = xTurn ? arrow::topo::convertRadToAlidadUnits(xTurn / (180.0 / M_PI)): 0.0;
    polar._e     = yTurn ? arrow::topo::convertRadToAlidadUnits(yTurn / (180.0 / M_PI)) : 0.0;
    qDebug() << "11111111111"<< xTurn << polar._angle;

    // Прямая геодезическая задача (получаем координаты СК42)
    qDebug() << "--> Прямая геодезическая задача: определяем координаты точки ...";
    arrow::topo::point skPoint = arrow::topo::pgz(
                arrow::topo::point(
                    pointDevice->sk42._x,
                    pointDevice->sk42._y,
                    pointDevice->sk42._h),
                polar);

    // Получаем гео.координаты + ск42
    pointObject = new arrow::topo::result_convertPoint(arrow::topo::convertSkToWsg(skPoint));

    // Выводим результаты на форму
    ui->lineEdit_xObject->setText(QString::number(pointObject->lat_wsg));
    ui->lineEdit_yObject->setText(QString::number(pointObject->lon_wsg));
    ui->lineEdit_hObject->setText(QString::number(pointObject->h_wsg));

    this->saveInfoToFile(PointType::Object);

    // Наносим полученную точку на карту
    emit addMapPoint(pointObject->lat_wsg, pointObject->lon_wsg, "red");
}



// --------------------------------------------------------------
// запрос на истинный север
// --------------------------------------------------------------

void Maket::on_doubleSpinBox_dirTurn_valueChanged(double arg1)
{
    // Обновляем дир.угол
    gradTurnNorth = arg1;

    // Обновляем дир.угол устройства по OX
    double tempTurn = fmod((ui->lineEdit_xTurnTemp->text().toDouble() + gradTurnNorth), 360);
    ui->lineEdit_xTurn->setText(QString::number(tempTurn));
}

void Maket::on_lineEdit_xTurnTemp_textChanged(const QString &arg1)
{
    // Обновляем дир.угол устройства по OX
    double tempTurn = fmod((ui->lineEdit_xTurnTemp->text().toDouble() + gradTurnNorth), 360);
    ui->lineEdit_xTurn->setText(QString::number(tempTurn));
}

void Maket::on_checkBox_getDirTurn_clicked(bool checked)
{
    ui->groupBox_tn->setVisible(checked);
//    ui->groupBox_object->setVisible(!checked);
}

void Maket::on_btn_cleanMap_clicked()
{
    emit cleanMapPoint();
}


