#include "topocalculation.h"
#include <QtMath>
#include <QPoint>
#include <proj_api.h>

const double CF_SDP_TO_RAD          = 0.001047198; // Коэффициент перевода угла из мду в рад

// Приведение угла в рад в диапазон [0; 2*Пи)
double normalizeAngle(double angle){
    double _angle (angle);
    while(_angle < 0) _angle+= 2*M_PI;
    while(_angle >= 2*M_PI) _angle-= 2*M_PI;
    return _angle;
}
// Приведение угла в мду в диапазон [0; 6000)
int normalizeAngleMdu(int angle){
    int _angle (angle);
    while(_angle < 0) _angle+= 6000;
    while(_angle >= 6000) _angle-= 6000;
    return _angle;
}
// Перевод угла из мду в рад
double arrow::topo::convertAlidadUnitsToRad(int angle_alidadUnits){
    return normalizeAngle(static_cast<double>(angle_alidadUnits) * CF_SDP_TO_RAD);
}
// Перевод угла из рад в мду
int arrow::topo::convertRadToAlidadUnits(double angle_rad) {
    return normalizeAngleMdu(qRound(angle_rad / CF_SDP_TO_RAD));
}

// Дирекционный угол из точки from на точку to, рад
double angleDirection(QPoint from, QPoint to){
    if(from.x() == to.x()){
        if(from.y() == to.y())
            return 0.0;
        else if(from.y() < to.y())
            return M_PI / 2.0;
        else
            return 3 * M_PI / 2.0;
    }
    double angle = atan((from.y() - to.y())/static_cast<double>(from.x() - to.x()));
    if(from.x() > to.x())
        angle+=M_PI;
    normalizeAngle(angle);
    return angle;
}
// ПГЗ
QPoint directGP(double coordX, double coordY, double angle, double dist){
    //  по полярным координатам цели (D, a1)
    //  координаты цели (x1, y1)
    //  находим ТСР (x, y)
    double r1(0.0), dx(0.0), dy(0.0), dx1(0.0), dy1(0.0);

    if ((angle > 0.0) && (angle <= (0.5 * M_PI)))
        r1 = angle;
    else if ((angle > (M_PI / 2)) && (angle <= M_PI))
        r1 = (M_PI - angle);
    else if ((angle > M_PI) && (angle <= (M_PI * 1.5)))
        r1 = (angle - M_PI);
    else
        r1 = (2 * M_PI - angle);

    dx1 = dist * cos(r1);
    dy1 = dist * sin(r1);

    if (((angle >= 0.0)             && (angle <= (0.5 * M_PI))) ||
        ((angle > (1.5 * M_PI))    && (angle <= (2.0 * M_PI))))
        dx = dx1;
    else
        dx = - dx1;

    if ((angle > 0.0) && (angle <= M_PI))
        dy = dy1;
    else
        dy = -dy1;

    return QPoint(qRound(coordX + dx), qRound(coordY + dy));
}

// Вычисление сближения меридианов по координатам точки в град
double getMeridian(double x, double y){
    return (y - (6 * qFloor(y / 6.0 + 1) - 3)) * qSin(qDegreesToRadians(x));
}

// Получение кол-ва дней с начала года
int NumberOfDaySinceYearBegining(int month, int dayOfMonth, int year){
    int correction = 0;
    if( year % 4 == 0 && (year % 100 != 0 || year % 400 == 0 ) ) {
        if( month >= 3 )
            correction = 1;
    }
    if( month == 3 )
        correction = correction - 1;
    else if( month == 2 || month == 6 || month == 7)
        correction = correction + 1;
    else if( month == 8 )
        correction = correction + 2;
    else if( month == 9 || month == 10 )
        correction = correction + 3;
    else if( month == 11 || month == 12 )
        correction = correction + 4;
    return ( month -1 ) * 30 + correction + dayOfMonth;
}
/**
 * @brief Расчет дирекционного угла светила на заданный момент времени
 * @param[in] lat, lon - широта и долгота точки, град
 * @param[in] date, time - дата и время, на которое рассчитывается дирекционный угол
 * @param[in] offset - поправка времени (отличие от utc), сек
 * @param[in] meridian - сближение меридианов, град
 * @param[out] directSun - дирекционный угол светила, мду
 * @param[out] hSun - угол возвышения Солнца, мду
 */
void calculateDirectSun(double lat, double lon, QDate date, QTime time, int offset, double meridian, int& directSun, int& hSun){
    double nDay = NumberOfDaySinceYearBegining(date.month(), date.day(), date.year());
    nDay = nDay + 1 + (time.hour() - 24 + time.minute() / 60.0)/ 24.0;
    double B_rad = qDegreesToRadians(0.9863013699 * ( nDay - 81));
    double ss_rad = qDegreesToRadians(23.45 * qSin(B_rad));
    double n = 9.87 * std::sin(2 * B_rad) - 7.53 * qCos(B_rad) - 1.5 *  qSin(B_rad);
    double TC = 4 * ( lon - 15 * ( offset/3600.0) ) + n;
    double time_sol = time.hour() + (time.minute() + TC) / 60.0;
    double Ch_rad = normalizeAngle(qDegreesToRadians(15 * (time_sol - 12)));
    double A_sol_rad = qAsin(qSin(ss_rad)*qSin(qDegreesToRadians(lat)) + qCos(ss_rad)*qCos(qDegreesToRadians(lat))*qCos(Ch_rad));
    double Am_rad = qAcos((qSin(ss_rad)*qCos(qDegreesToRadians(lat)) + qCos(ss_rad)*qSin(qDegreesToRadians(lat))*qCos(Ch_rad)) / qCos(A_sol_rad));
    if(time_sol >= 12)
        Am_rad = 2 * M_PI - Am_rad;
    directSun = arrow::topo::convertRadToAlidadUnits(Am_rad - qDegreesToRadians(meridian));
    hSun = arrow::topo::convertRadToAlidadUnits(A_sol_rad);
    if(hSun > 3000)
        hSun -= 6000;
}

double arrow::topo::distanceTopo(double x1, double y1, double x2, double y2){
    return qSqrt((x1-x2) * (x1-x2) + (y1-y2) * (y1-y2));
}

double arrow::topo::distanceTopo(arrow::topo::point a, arrow::topo::point b){
    return distanceTopo(a._x, a._y, b._x, b._y);
}

double arrow::topo::distance(arrow::topo::point a, arrow::topo::point b){
    double dist = distanceTopo(a, b);
    if(a._h <= WRONG_ALTITUDE || b._h <= WRONG_ALTITUDE)
        return dist;
    int delta_h = qAbs(b._h - a._h);
    return qSqrt(dist * dist + delta_h * delta_h);
}

arrow::topo::point arrow::topo::pgz(point a, point_polar b){
    if(qRound(b._distance) <= 0 && qRound(b._distance_topo) <= 0)
        return a;
    double dist = b._distance_topo;
    if(qRound(b._distance_topo) <= 0)
        dist = b._distance * qCos(convertAlidadUnitsToRad(b._e));
    QPoint p = directGP(a._x, a._y, convertAlidadUnitsToRad(b._angle), dist);
    point res;
    res._h = a._h + qRound(dist * qTan(convertAlidadUnitsToRad(b._e)));
    if(a._h <= WRONG_ALTITUDE)
        res._h = WRONG_ALTITUDE;
    res._x = p.x();
    res._y = p.y();
    return res;
}

arrow::topo::point_polar arrow::topo::ogz(point a, point b){
    double dist = distanceTopo(a, b);
    if(qRound(dist) == 0)
        return point_polar(0,0,0,0);
    point_polar res;
    res._distance_topo = dist;
    res._angle = convertRadToAlidadUnits(angleDirection(QPoint(a._x, a._y), QPoint(b._x, b._y)));
    int delta_h = b._h - a._h;
    if(a._h > WRONG_ALTITUDE && b._h > WRONG_ALTITUDE){
        res._e = convertRadToAlidadUnits(qAtan(delta_h / dist));
        if(res._e >= 3000) res._e -= 6000;
        res._distance = qSqrt(dist * dist + delta_h * delta_h);
    }
    return res;
}

arrow::topo::point arrow::topo::getPointForDirectAngle(arrow::topo::point a, int angle_a, int ea, arrow::topo::point b, int angle_b, int eb, bool* isOk){
    point res;
    angle_a = normalizeAngleMdu(angle_a);
    angle_b = normalizeAngleMdu(angle_b);
    if(angle_b == angle_a || qAbs(angle_b - angle_a) == 3000){
        if(isOk != nullptr)
            *isOk = false;
        return res;
    }

    double angle_ap, angle_bp;
    if(angle_a > 3000) angle_ap = convertAlidadUnitsToRad(angle_a - 3000);
    else angle_ap = convertAlidadUnitsToRad(angle_a + 3000);
    if(angle_b > 3000) angle_bp = convertAlidadUnitsToRad(angle_b - 3000);
    else angle_bp = convertAlidadUnitsToRad(angle_b + 3000);

    double angle_ab = angleDirection(QPoint(a._x, a._y), QPoint(b._x, b._y));
    double dist_ab = distanceTopo(a, b);

    double angle_apb = convertAlidadUnitsToRad(angle_b - angle_a);
    double angle_abp = normalizeAngle(angle_ab - angle_bp + M_PI);
    double angle_pab = M_PI -  angle_apb - angle_abp;

    double dist_ap = dist_ab * qSin(angle_abp) / qSin(angle_apb);
    double dist_bp = dist_ab * qSin(angle_pab) / qSin(angle_apb);

    res._x = qRound((a._x + b._x + dist_ap * qCos(angle_ap) + dist_bp * qCos(angle_bp)) / 2.0);
    res._y = qRound((a._y + b._y + dist_ap * qSin(angle_ap) + dist_bp * qSin(angle_bp)) / 2.0);

    if(a._h > WRONG_ALTITUDE && b._h > WRONG_ALTITUDE){
        res._h = qRound((a._h + b._h -
                   dist_ap * qSin(convertAlidadUnitsToRad(ea)) - dist_bp * qSin(convertAlidadUnitsToRad(eb))) / 2.0);
    }
    if(isOk != nullptr)
        *isOk = true;
    return res;
}

arrow::topo::point arrow::topo::getPointForAngle(arrow::topo::point a, int ea, arrow::topo::point b, int eb, arrow::topo::point c, int ec, int angle_ab, int angle_ac, bool *isOk){
    point res;
    angle_ac = normalizeAngleMdu(angle_ac);
    angle_ab = normalizeAngleMdu(angle_ab);
    if(isOk != nullptr)
        *isOk = false;
    if(angle_ac == 0 || angle_ac == 3000 || angle_ab == 0 || angle_ab == 3000)
        return res;
    double ctg_ac = qCos(convertAlidadUnitsToRad(angle_ac)) / qSin(convertAlidadUnitsToRad(angle_ac));
    double ctg_ab = qCos(convertAlidadUnitsToRad(angle_ab)) / qSin(convertAlidadUnitsToRad(angle_ab));
    double ctg_ap = (b._y - a._y) * ctg_ab + (a._y - c._y) * ctg_ac + c._x - b._x;
    if(qFuzzyCompare(ctg_ap + 1.0, 1.0))
        return res;
    ctg_ap = ((b._x - a._x) * ctg_ab + (a._x - c._x) * ctg_ac + b._y - c._y) / ctg_ap;
    if(qFuzzyCompare(ctg_ap + ctg_ab + 1.0, 1.0) || qFuzzyCompare(ctg_ap + ctg_ac + 1.0, 1.0))
        return res;
    double ctg_bp = (ctg_ap * ctg_ab - 1) / (ctg_ap + ctg_ab);
    double ctg_cp = (ctg_ap * ctg_ac - 1) / (ctg_ap + ctg_ac);

    double x = 0, y = 0, tmp = 0;
    // Xp1, Yp1
    tmp = ctg_bp - ctg_ap;
    if(qFuzzyCompare(tmp + 1.0, 1.0))
        return res;
    tmp = (b._y * ctg_bp - a._y * ctg_ap + a._x - b._x) / tmp;
    y += tmp;
    x += (tmp - a._y) * ctg_ap + a._x;
    // Xp2, Yp2
    tmp = ctg_cp - ctg_bp;
    if(qFuzzyCompare(tmp + 1.0, 1.0))
        return res;
    tmp = (c._y * ctg_cp - b._y * ctg_bp + b._x - c._x) / tmp;
    y += tmp;
    x += (tmp - b._y) * ctg_bp + b._x;
    // Xp3, Yp3
    tmp = ctg_cp - ctg_ap;
    if(qFuzzyCompare(tmp + 1.0, 1.0))
        return res;
    tmp = (c._y * ctg_cp - a._y * ctg_ap + a._x - c._x) / tmp;
    y += tmp;
    x += (tmp - a._y) * ctg_ap + a._x;

    x = x / 3;
    y = y / 3;

    double h = 0;
    if(a._h <= WRONG_ALTITUDE || b._h <= WRONG_ALTITUDE || c._h <= WRONG_ALTITUDE)
        h = WRONG_ALTITUDE;
    else{
        h += (a._h - distanceTopo(a._x, a._y, x, y) * qSin(convertAlidadUnitsToRad(ea)));
        h += (b._h - distanceTopo(b._x, b._y, x, y) * qSin(convertAlidadUnitsToRad(eb)));
        h += (c._h - distanceTopo(c._x, c._y, x, y) * qSin(convertAlidadUnitsToRad(ec)));
        h = h / 3;
    }
    if(isOk != nullptr)
        *isOk = true;
    res._h = qRound(h);
    res._x = qRound(x);
    res._y = qRound(y);
    return res;
}

arrow::topo::point arrow::topo::getPointForDistance(arrow::topo::point a, int ea, arrow::topo::point b, int eb, int da, int db, bool *isOk){
    if(da == 0){
        if(isOk != nullptr)
            *isOk = true;
        return a;
    }
    if(db == 0){
        if(isOk != nullptr)
            *isOk = true;
        return b;
    }
    if(isOk != nullptr)
        *isOk = false;
    point res;
    double dist_pa_topo = da * qCos(convertAlidadUnitsToRad(ea));
    double dist_pb_topo = db * qCos(convertAlidadUnitsToRad(eb));
    double dist_ab = distanceTopo(a, b);
    if(qFuzzyCompare(dist_ab + 1.0, 1.0))
        return res;
    double angle_ap = angleDirection(QPoint(a._x, a._y), QPoint(b._x, b._y)) + qAcos((dist_ab * dist_ab + dist_pa_topo * dist_pa_topo - dist_pb_topo * dist_pb_topo) / (2 * dist_ab * dist_pa_topo));
    res._x = qRound(a._x + dist_pa_topo * qCos(angle_ap));
    res._y = qRound(a._y + dist_pa_topo * qSin(angle_ap));
    if(a._h == WRONG_ALTITUDE)
        res._h = WRONG_ALTITUDE;
    else
        res._h = qRound(a._h - dist_pa_topo * qSin(convertAlidadUnitsToRad(ea)));
    if(isOk != nullptr)
        *isOk = true;
    return res;
}

arrow::topo::point arrow::topo::getPointForShortBase(arrow::topo::point kt, int direct_pk, int distance_base, int angle_a, int angle_b, bool *isOk){
    double dist = qSin(convertAlidadUnitsToRad(3000 - angle_a - angle_b));
    if(isOk != nullptr)
        *isOk = false;
    point res;
    if(qFuzzyCompare(dist + 1.0, 1.0))
        return res;
    dist = distance_base * qSin(convertAlidadUnitsToRad(angle_b)) / dist;
    if(isOk != nullptr)
        *isOk = true;
    return pgz(point(kt._x, kt._y), point_polar(-1, dist, direct_pk + 3000, 0));
}

arrow::topo::result_angleShineForTime arrow::topo::angleShineForTime(double lat, double lon, int offset, QDate date, QTime time, arrow::topo::Shine shine){
    result_angleShineForTime res;
    if(shine == SUN){
        int nDay = NumberOfDaySinceYearBegining(date.month(), date.day(), date.year());
        double B = qDegreesToRadians(360 * ( nDay - 81) / 365.0);
        double ss = qDegreesToRadians(23.45 * qSin(B));
        double n = 9.87 * qSin(2 * B) - 7.53 * qCos(B) - 1.5 *  qSin(B);
        double TC = (4 * ( lon - 15 * ( offset/3600.0) ) + n) / 60.0;
        double v1 =  ( qSin(qDegreesToRadians(0.86220)) / ( ( qCos(qDegreesToRadians(lat)) * qCos(ss)) ));
        double v2 =  ( qTan(qDegreesToRadians(lat)) * qTan(ss) );
        double v3 = qRadiansToDegrees(std::acos((- v1) - v2 )) / 15.0;
        double TimeSunrise = 12  - v3 - TC;
        double TimeSunset  = 12  + v3 - TC;
        double meridian = getMeridian(lat, lon);
        calculateDirectSun(lat, lon, date, time, offset, meridian, res.direct_angle_shine, res.e);
        res.sunrise = QTime(qFloor(TimeSunrise), qFloor((TimeSunrise - qFloor(TimeSunrise)) * 60.0));
        res.sunset  = QTime(qFloor(TimeSunset), qFloor((TimeSunset - qFloor(TimeSunset)) * 60.0));
        res.meridian = convertRadToAlidadUnits(qDegreesToRadians(meridian));
        if(res.meridian > 3000)
            res.meridian -= 6000;
        res.azimut = res.direct_angle_shine + res.meridian;
        res._isCalculate = true;
    }
    else
        res._errorString = QString::fromUtf8("Для данного светила не реализовано вычисление");
    return res;
}

arrow::topo::result_convertPoint arrow::topo::convertWsgToSk(double lat, double lon, int h){
    result_convertPoint res;
    res.lat_wsg = lat;
    res.lon_wsg = lon;
    res.h_wsg = h;
    double h_d = h;
    int zoneTo =  ((((uint32_t) (lon < 0 ? 360. + lon : lon)) / 6U) % 60U + 1U);
    if ( zoneTo < 0 || zoneTo > 60 ){
        res._errorString = QString("В СК 42 не существует зоны для перевода в зоны %1").arg(zoneTo);
        return res;
    }

    lat = lat/(180/M_PI);
    lon = lon/(180/M_PI);

    projPJ pj_wgs84_from, pj_sk42_to, pj_sk_to;

    std::string  sZoneTo = zoneTo < 10 ?
                ( std::string("+init=epsg:2840") +std::to_string(zoneTo) ) :
                ( std::string("+init=epsg:284") +std::to_string(zoneTo) );

    if (!(pj_sk42_to = pj_init_plus(sZoneTo.c_str()) ) ){
        res._errorString = QString("Ошибка перевода к СК-42");
        return res;
    }
    if (!(pj_wgs84_from = pj_init_plus( ( std::string("+init=epsg:4326")).c_str() ) ) ){
        res._errorString = QString("Ошибка перевода к СК-42");
        return res;
    }
    if (!(pj_sk_to = pj_init_plus( ( std::string("+init=epsg:4284")).c_str() ) ) ){
        res._errorString = QString("Ошибка перевода к геодезическим координатам СК-42");
        return res;
    }
    int rc;
    if(h <= WRONG_ALTITUDE)
        rc = pj_transform(pj_wgs84_from, pj_sk42_to, 1, 1, &lon, &lat, NULL );
    else
        rc = pj_transform(pj_wgs84_from, pj_sk42_to, 1, 1, &lon, &lat, &h_d );

    if( rc != 0 ) {
        res._errorString = QString("Ошибка перевода из WGS84 к СК-42 зоне %2 (%3, %4). Код ошибки %1").arg(rc).arg(zoneTo).arg(lat, 0, 'f', 6).arg(lon, 0, 'f', 6);
        return res;
    }
    res.sk42._x = qRound(lat);
    res.sk42._y = qRound(lon);
    res.sk42._h = qRound(h_d);

    double y = res.sk42._y;
    double x = res.sk42._x;
    rc = pj_transform(pj_sk42_to, pj_sk_to, 1, 1, &y, &x, NULL );
    x = x*(180/M_PI);
    y = y*(180/M_PI);
    if( rc != 0 ){
        res._errorString = QString("Ошибка перевода из зоны %2 к геодезической СК-42 (%3, %4). Код ошибки %1").arg(rc).arg(zoneTo).arg(x, 0, 'f', 6).arg(y, 0, 'f', 6);
        return res;
    }
    res.lat_sk42 = x;
    res.lon_sk42 = y;

    pj_free(pj_wgs84_from);
    pj_free(pj_sk42_to);
    pj_free(pj_sk_to);
    res.meridian = convertRadToAlidadUnits(qDegreesToRadians(getMeridian(res.lat_wsg, res.lon_wsg)));
    if(res.meridian > 3000)
        res.meridian -= 6000;
    res._isCalculate = true;
    return res;
}

arrow::topo::result_convertPoint arrow::topo::convertSkToWsg(arrow::topo::point p){
    result_convertPoint res;
    res.sk42 = p;
    double y = p._y;
    double x = p._x;
    double h = p._h;
    int zoneFrom =static_cast<int>(y / 1000000.);
    if ( zoneFrom < 0 || zoneFrom > 60 ){
        res._errorString = QString("В СК 42 не существует зоны для перевода из зоны %1").arg(zoneFrom);
        return res;
    }

    projPJ pj_sk42_from, pj_wgs84_to, pj_sk_to;

    std::string  sZoneFrom = zoneFrom < 10 ?
                ( std::string("+init=epsg:2840") +std::to_string(zoneFrom) ) :
                ( std::string("+init=epsg:284") +std::to_string(zoneFrom) );

    if (!(pj_sk42_from = pj_init_plus(sZoneFrom.c_str())) ){
        res._errorString = QString("Ошибка перевода к WGS-84");
        return res;
    }
    if (!(pj_wgs84_to = pj_init_plus( ( std::string("+init=epsg:4326")).c_str() ) ) ){
        res._errorString = QString("Ошибка перевода к WGS-84");
        return res;
    }
    if (!(pj_sk_to = pj_init_plus( ( std::string("+init=epsg:4284")).c_str() ) ) ){
        res._errorString = QString("Ошибка перевода к геодезическим координатам СК-42");
        return res;
    }

    int rc;
    if(p._h <= WRONG_ALTITUDE)
        rc = pj_transform(pj_sk42_from, pj_wgs84_to, 1, 1, &y, &x, NULL );
    else
        rc = pj_transform(pj_sk42_from, pj_wgs84_to, 1, 1, &y, &x, &h );
    x = x*(180/M_PI);
    y = y*(180/M_PI);
    if( rc != 0 ){
        res._errorString = QString("Ошибка перевода из зоны %2 к WGS84 (%3, %4). Код ошибки %1").arg(rc).arg(zoneFrom).arg(x, 0, 'f', 6).arg(y, 0, 'f', 6);
        return res;
    }
    res.lat_wsg = x;
    res.lon_wsg = y;
    res.h_wsg = qRound(h);

    y = p._y;
    x = p._x;
    rc = pj_transform(pj_sk42_from, pj_sk_to, 1, 1, &y, &x, NULL );
    x = x*(180/M_PI);
    y = y*(180/M_PI);
    if( rc != 0 ){
        res._errorString = QString("Ошибка перевода из зоны %2 к геодезической СК-42 (%3, %4). Код ошибки %1").arg(rc).arg(zoneFrom).arg(x, 0, 'f', 6).arg(y, 0, 'f', 6);
        return res;
    }
    res.lat_sk42 = x;
    res.lon_sk42 = y;

    pj_free(pj_sk42_from);
    pj_free(pj_wgs84_to);
    pj_free(pj_sk_to);
    res.meridian = convertRadToAlidadUnits(qDegreesToRadians(getMeridian(res.lat_wsg, res.lon_wsg)));
    if(res.meridian > 3000)
        res.meridian -= 6000;
    res._isCalculate = true;
    return res;
}
