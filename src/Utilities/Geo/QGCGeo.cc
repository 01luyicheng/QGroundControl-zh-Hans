/****************************************************************************
 *
 * (c) 2009-2024 QGROUNDCONTROL PROJECT <http://www.qgroundcontrol.org>
 *
 * QGroundControl is licensed according to the terms in the file
 * COPYING.md in the root of the source code directory.
 *
 ****************************************************************************/

#include "QGCGeo.h"

#include <cmath>
#include <iterator>

#include <GeographicLib/Geocentric.hpp>
#include <GeographicLib/Geodesic.hpp>
#include <GeographicLib/GeodesicLine.hpp>
#include <GeographicLib/LocalCartesian.hpp>
#include <GeographicLib/MGRS.hpp>
#include <GeographicLib/PolygonArea.hpp>
#include <GeographicLib/UTMUPS.hpp>

#include <QtCore/QLocale>
#include <QtCore/QRegularExpression>
#include <QtCore/QString>

#include "QGCLoggingCategory.h"

QGC_LOGGING_CATEGORY(QGCGeoLog, "Utilities.QGCGeo")

namespace QGCGeo {

// ============================================================================
// NED (North-East-Down) Local Tangent Plane
// ============================================================================

void convertGeoToNed(const QGeoCoordinate& coord, const QGeoCoordinate& origin, double& x, double& y, double& z)
{
    if (coord == origin) {
        x = y = z = 0.0;
        return;
    }

    // Handle NaN altitude (QGeoCoordinate without altitude set)
    const double originAlt = std::isnan(origin.altitude()) ? 0.0 : origin.altitude();
    const double coordAlt = std::isnan(coord.altitude()) ? 0.0 : coord.altitude();

    double east, north, up;
    GeographicLib::LocalCartesian ltp(origin.latitude(), origin.longitude(), originAlt, GeographicLib::Geocentric::WGS84());
    ltp.Forward(coord.latitude(), coord.longitude(), coordAlt, east, north, up);

    // Convert ENU to NED
    x = north;
    y = east;
    z = -up;
}

void convertNedToGeo(double x, double y, double z, const QGeoCoordinate& origin, QGeoCoordinate& coord)
{
    // Convert NED to ENU
    const double east = y;
    const double north = x;
    const double up = -z;

    // Handle NaN altitude
    const double originAlt = std::isnan(origin.altitude()) ? 0.0 : origin.altitude();

    double lat, lon, alt;
    GeographicLib::LocalCartesian ltp(origin.latitude(), origin.longitude(), originAlt, GeographicLib::Geocentric::WGS84());
    ltp.Reverse(east, north, up, lat, lon, alt);

    coord.setLatitude(lat);
    coord.setLongitude(lon);
    coord.setAltitude(alt);
}

// ============================================================================
// ENU (East-North-Up) Local Tangent Plane
// ============================================================================

QVector3D convertGpsToEnu(const QGeoCoordinate& coord, const QGeoCoordinate& ref)
{
    double x, y, z;
    GeographicLib::LocalCartesian ltp(ref.latitude(), ref.longitude(), ref.altitude(), GeographicLib::Geocentric::WGS84());
    ltp.Forward(coord.latitude(), coord.longitude(), coord.altitude(), x, y, z);
    return QVector3D(x, y, z);
}

QGeoCoordinate convertEnuToGps(const QVector3D& enu, const QGeoCoordinate& ref)
{
    double lat, lon, alt;
    GeographicLib::LocalCartesian ltp(ref.latitude(), ref.longitude(), ref.altitude(), GeographicLib::Geocentric::WGS84());
    ltp.Reverse(enu.x(), enu.y(), enu.z(), lat, lon, alt);
    return QGeoCoordinate(lat, lon, alt);
}

// ============================================================================
// ECEF (Earth-Centered Earth-Fixed)
// ============================================================================

QVector3D convertGeodeticToEcef(const QGeoCoordinate& coord)
{
    double x, y, z;
    GeographicLib::Geocentric::WGS84().Forward(coord.latitude(), coord.longitude(), coord.altitude(), x, y, z);
    return QVector3D(x, y, z);
}

QGeoCoordinate convertEcefToGeodetic(const QVector3D& ecef)
{
    double lat, lon, alt;
    GeographicLib::Geocentric::WGS84().Reverse(ecef.x(), ecef.y(), ecef.z(), lat, lon, alt);
    return QGeoCoordinate(lat, lon, alt);
}

QVector3D convertEcefToEnu(const QVector3D& ecef, const QGeoCoordinate& ref)
{
    // ECEF -> Geodetic
    double lat, lon, h;
    GeographicLib::Geocentric::WGS84().Reverse(ecef.x(), ecef.y(), ecef.z(), lat, lon, h);

    // Geodetic -> ENU
    double x, y, z;
    GeographicLib::LocalCartesian ltp(ref.latitude(), ref.longitude(), ref.altitude(), GeographicLib::Geocentric::WGS84());
    ltp.Forward(lat, lon, h, x, y, z);
    return QVector3D(x, y, z);
}

QVector3D convertEnuToEcef(const QVector3D& enu, const QGeoCoordinate& ref)
{
    // ENU -> Geodetic
    double lat, lon, h;
    GeographicLib::LocalCartesian ltp(ref.latitude(), ref.longitude(), ref.altitude(), GeographicLib::Geocentric::WGS84());
    ltp.Reverse(enu.x(), enu.y(), enu.z(), lat, lon, h);

    // Geodetic -> ECEF
    double x, y, z;
    GeographicLib::Geocentric::WGS84().Forward(lat, lon, h, x, y, z);
    return QVector3D(x, y, z);
}

// ============================================================================
// UTM (Universal Transverse Mercator)
// ============================================================================

int convertGeoToUTM(const QGeoCoordinate& coord, double& easting, double& northing)
{
    try {
        int zone;
        bool northp;
        GeographicLib::UTMUPS::Forward(coord.latitude(), coord.longitude(), zone, northp, easting, northing);
        return zone;
    } catch (const GeographicLib::GeographicErr& e) {
        qCDebug(QGCGeoLog) << e.what();
        return 0;
    }
}

bool convertUTMToGeo(double easting, double northing, int zone, bool southhemi, QGeoCoordinate& coord)
{
    try {
        double lat, lon;
        GeographicLib::UTMUPS::Reverse(zone, !southhemi, easting, northing, lat, lon);
        coord.setLatitude(lat);
        coord.setLongitude(lon);
        return true;
    } catch (const GeographicLib::GeographicErr& e) {
        qCDebug(QGCGeoLog) << e.what();
        return false;
    }
}

// ============================================================================
// MGRS (Military Grid Reference System)
// ============================================================================

QString convertGeoToMGRS(const QGeoCoordinate& coord)
{
    try {
        int zone;
        bool northp;
        double x, y;
        GeographicLib::UTMUPS::Forward(coord.latitude(), coord.longitude(), zone, northp, x, y);

        std::string mgrs;
        GeographicLib::MGRS::Forward(zone, northp, x, y, coord.latitude(), 5, mgrs);

        // Format with spaces: "32TMT6588647092" -> "32TMT 65886 47092"
        const QString qstr = QString::fromStdString(mgrs);
        for (int i = qstr.length() - 1; i >= 0; i--) {
            if (!qstr.at(i).isDigit()) {
                const int numLen = (qstr.length() - i - 1) / 2;
                return qstr.left(i + 1) + " " + qstr.mid(i + 1, numLen) + " " + qstr.mid(i + 1 + numLen);
            }
        }
        return qstr;
    } catch (const GeographicLib::GeographicErr& e) {
        qCDebug(QGCGeoLog) << e.what();
        return QString();
    }
}

bool convertMGRSToGeo(const QString& mgrs, QGeoCoordinate& coord)
{
    try {
        int zone, prec;
        bool northp;
        double x, y;
        GeographicLib::MGRS::Reverse(mgrs.simplified().replace(" ", "").toStdString(), zone, northp, x, y, prec);

        double lat, lon;
        GeographicLib::UTMUPS::Reverse(zone, northp, x, y, lat, lon);

        coord.setLatitude(lat);
        coord.setLongitude(lon);
        return true;
    } catch (const GeographicLib::GeographicErr& e) {
        qCDebug(QGCGeoLog) << e.what();
        return false;
    }
}

// ============================================================================
// DMS (Degrees Minutes Seconds)
// ============================================================================

QString convertDegreesToDMS(double value, bool isLatitude)
{
    const QChar hemisphere = isLatitude ? ((value < 0) ? QLatin1Char('S') : QLatin1Char('N')) : ((value < 0) ? QLatin1Char('W') : QLatin1Char('E'));

    // Round once in hundredths of a second so seconds never display as 60.00
    const qint64 hundredths = std::llround(std::abs(value) * 360000.0);
    const qint64 degrees = hundredths / 360000;
    const qint64 minutes = (hundredths % 360000) / 6000;
    const double seconds = static_cast<double>(hundredths % 6000) / 100.0;

    return QStringLiteral("%1° %2' %3\" %4").arg(degrees).arg(minutes).arg(seconds, 0, 'f', 2).arg(hemisphere);
}

double convertDMSToDegrees(const QString& text, bool isLatitude, bool* ok)
{
    if (ok) {
        *ok = false;
    }

    QString s = text.trimmed().toUpper();
    if (s.isEmpty()) {
        return 0.0;
    }

    // Optional hemisphere letter, leading or trailing
    const QChar positive = isLatitude ? QLatin1Char('N') : QLatin1Char('E');
    const QChar negative = isLatitude ? QLatin1Char('S') : QLatin1Char('W');
    QChar hemisphere;
    if (s.back().isLetter()) {
        hemisphere = s.back();
        s.chop(1);
    } else if (s.front().isLetter()) {
        hemisphere = s.front();
        s.remove(0, 1);
    }
    if (!hemisphere.isNull() && (hemisphere != positive) && (hemisphere != negative)) {
        return 0.0;
    }

    // Degree/minute/second marks (ASCII and typographic) act as separators
    static const QRegularExpression marks(QStringLiteral("[°º'\"′″]"));
    s.replace(marks, QStringLiteral(" "));
    static const QRegularExpression whitespace(QStringLiteral("\\s+"));
    const QStringList fields = s.split(whitespace, Qt::SkipEmptyParts);
    if (fields.isEmpty() || (fields.size() > 3)) {
        return 0.0;
    }

    double values[3] = {0.0, 0.0, 0.0};
    for (qsizetype i = 0; i < fields.size(); i++) {
        bool fieldOk = false;
        values[i] = QLocale::c().toDouble(fields.at(i), &fieldOk);
        if (!fieldOk || !std::isfinite(values[i])) {
            return 0.0;
        }
    }

    const bool negativeDegrees = fields.at(0).startsWith(QLatin1Char('-'));
    const double minutes = values[1];
    const double seconds = values[2];
    if ((minutes < 0) || (minutes >= 60) || (seconds < 0) || (seconds >= 60)) {
        return 0.0;
    }
    // Only whole degrees may be followed by minutes, and only whole minutes by seconds
    if (((fields.size() > 1) && (values[0] != std::trunc(values[0]))) || ((fields.size() > 2) && (minutes != std::trunc(minutes)))) {
        return 0.0;
    }
    // A '-' together with a hemisphere letter is ambiguous
    if (negativeDegrees && !hemisphere.isNull()) {
        return 0.0;
    }

    double degrees = std::abs(values[0]) + (minutes / 60.0) + (seconds / 3600.0);
    if (negativeDegrees || (hemisphere == negative)) {
        degrees = -degrees;
    }
    if (std::abs(degrees) > (isLatitude ? 90.0 : 180.0)) {
        return 0.0;
    }

    if (ok) {
        *ok = true;
    }
    return degrees;
}

bool convertDMSToGeo(const QString& latitude, const QString& longitude, QGeoCoordinate& coord)
{
    bool latOk = false;
    bool lonOk = false;
    const double lat = convertDMSToDegrees(latitude, true, &latOk);
    const double lon = convertDMSToDegrees(longitude, false, &lonOk);
    if (!latOk || !lonOk) {
        return false;
    }

    coord.setLatitude(lat);
    coord.setLongitude(lon);
    return true;
}

// ============================================================================
// Geodesic Calculations (Great Circle on Ellipsoid)
// ============================================================================

double geodesicDistance(const QGeoCoordinate& from, const QGeoCoordinate& to)
{
    double distance;
    GeographicLib::Geodesic::WGS84().Inverse(from.latitude(), from.longitude(), to.latitude(), to.longitude(), distance);
    return distance;
}

double geodesicAzimuth(const QGeoCoordinate& from, const QGeoCoordinate& to)
{
    double distance, azimuth1, azimuth2;
    GeographicLib::Geodesic::WGS84().Inverse(from.latitude(), from.longitude(), to.latitude(), to.longitude(), distance, azimuth1, azimuth2);

    // Normalize to [0, 360)
    if (azimuth1 < 0.0) {
        azimuth1 += 360.0;
    }
    return azimuth1;
}

QGeoCoordinate geodesicDestination(const QGeoCoordinate& from, double azimuth, double distance)
{
    double lat, lon;
    GeographicLib::Geodesic::WGS84().Direct(from.latitude(), from.longitude(), azimuth, distance, lat, lon);
    return QGeoCoordinate(lat, lon, from.altitude());
}

// ============================================================================
// Path and Polygon Calculations
// ============================================================================

double pathLength(const QList<QGeoCoordinate>& path)
{
    if (path.size() < 2) {
        return 0.0;
    }

    double totalLength = 0.0;
    for (int i = 1; i < path.size(); ++i) {
        totalLength += geodesicDistance(path[i - 1], path[i]);
    }
    return totalLength;
}

double polygonArea(const QList<QGeoCoordinate>& polygon)
{
    if (polygon.size() < 3) {
        return 0.0;
    }

    GeographicLib::PolygonArea poly(GeographicLib::Geodesic::WGS84());
    for (const QGeoCoordinate& coord : polygon) {
        poly.AddPoint(coord.latitude(), coord.longitude());
    }

    double perimeter, area;
    poly.Compute(false, true, perimeter, area);
    // Area sign indicates winding order (positive = counter-clockwise, negative = clockwise).
    // Return absolute value since we only care about magnitude.
    return qAbs(area);
}

double polygonPerimeter(const QList<QGeoCoordinate>& polygon)
{
    if (polygon.size() < 2) {
        return 0.0;
    }

    GeographicLib::PolygonArea poly(GeographicLib::Geodesic::WGS84());
    for (const QGeoCoordinate& coord : polygon) {
        poly.AddPoint(coord.latitude(), coord.longitude());
    }

    double perimeter, area;
    poly.Compute(false, true, perimeter, area);
    return perimeter;
}

QList<QGeoCoordinate> interpolatePath(const QGeoCoordinate& from, const QGeoCoordinate& to, int numPoints)
{
    QList<QGeoCoordinate> result;

    // Clamp to reasonable bounds to prevent excessive memory allocation
    if (numPoints < 2) {
        numPoints = 2;
    } else if (numPoints > kInterpolatePathMaxPoints) {
        qCWarning(QGCGeoLog) << "interpolatePath: numPoints" << numPoints << "exceeds maximum, clamping to" << kInterpolatePathMaxPoints;
        numPoints = kInterpolatePathMaxPoints;
    }

    if (from == to) {
        for (int i = 0; i < numPoints; ++i) {
            result.append(from);
        }
        return result;
    }

    // Create GeodesicLine for efficient multi-point interpolation
    const GeographicLib::GeodesicLine line = GeographicLib::Geodesic::WGS84().InverseLine(from.latitude(), from.longitude(), to.latitude(), to.longitude());

    const double totalDistance = line.Distance();
    const double altDiff = to.altitude() - from.altitude();

    for (int i = 0; i < numPoints; ++i) {
        const double fraction = static_cast<double>(i) / (numPoints - 1);
        const double distance = totalDistance * fraction;

        double lat, lon;
        line.Position(distance, lat, lon);

        const double alt = from.altitude() + altDiff * fraction;
        result.append(QGeoCoordinate(lat, lon, alt));
    }

    return result;
}

QGeoCoordinate interpolateAtDistance(const QGeoCoordinate& from, const QGeoCoordinate& to, double distance)
{
    if (from == to || distance <= 0.0) {
        return from;
    }

    const GeographicLib::GeodesicLine line = GeographicLib::Geodesic::WGS84().InverseLine(from.latitude(), from.longitude(), to.latitude(), to.longitude());

    const double totalDistance = line.Distance();

    if (distance >= totalDistance) {
        return to;
    }

    double lat, lon;
    line.Position(distance, lat, lon);

    // Linear altitude interpolation
    const double fraction = distance / totalDistance;
    const double alt = from.altitude() + (to.altitude() - from.altitude()) * fraction;

    return QGeoCoordinate(lat, lon, alt);
}

namespace {

// Krasovsky 1940 ellipsoid (China 1954 datum) constants used by GCJ-02.
constexpr double kGcj02A = 6378245.0;
constexpr double kGcj02Ee = 0.00669342162296594323;
constexpr double kPi = 3.14159265358979323846;

double gcj02TransformLat(double x, double y)
{
    double ret = -100.0 + 2.0 * x + 3.0 * y + 0.2 * y * y + 0.1 * x * y + 0.2 * std::sqrt(std::fabs(x));
    ret += (20.0 * std::sin(6.0 * x * kPi) + 20.0 * std::sin(2.0 * x * kPi)) * 2.0 / 3.0;
    ret += (20.0 * std::sin(y * kPi) + 40.0 * std::sin(y / 3.0 * kPi)) * 2.0 / 3.0;
    ret += (160.0 * std::sin(y / 12.0 * kPi) + 320.0 * std::sin(y * kPi / 30.0)) * 2.0 / 3.0;
    return ret;
}

double gcj02TransformLon(double x, double y)
{
    double ret = 300.0 + x + 2.0 * y + 0.1 * x * x + 0.1 * x * y + 0.1 * std::sqrt(std::fabs(x));
    ret += (20.0 * std::sin(6.0 * x * kPi) + 20.0 * std::sin(2.0 * x * kPi)) * 2.0 / 3.0;
    ret += (20.0 * std::sin(x * kPi) + 40.0 * std::sin(x / 3.0 * kPi)) * 2.0 / 3.0;
    ret += (150.0 * std::sin(x / 12.0 * kPi) + 300.0 * std::sin(x / 30.0 * kPi)) * 2.0 / 3.0;
    return ret;
}

bool gcj02OutOfChina(double lat, double lon)
{
    // Approximate extent of the GCJ-02 distortion, not a political boundary. The rectangle
    // formerly used here also covered Seoul and large areas outside mainland China. This
    // 69-point approximation is PRCoords' isInGoogle() polygon (CC0; pnpoly is BSD-3,
    // see the copyright and permission notice below). Lon/lat pairs.
    //
    // PRCoords is dedicated to the public domain under CC0 except for pnpoly:
    // Copyright (c) 1970-2003, Wm. Randolph Franklin
    //
    // Permission is hereby granted, free of charge, to any person obtaining a copy of this
    // software and associated documentation files (the "Software"), to deal in the Software
    // without restriction, including without limitation the rights to use, copy, modify,
    // merge, publish, distribute, sublicense, and/or sell copies of the Software, and to
    // permit persons to whom the Software is furnished to do so, subject to the following
    // conditions:
    //
    // 1. Redistributions of source code must retain the above copyright notice, this list
    //    of conditions and the following disclaimer.
    // 2. Redistributions in binary form must reproduce the above copyright notice, this
    //    list of conditions and the following disclaimer in the documentation and/or other
    //    materials provided with the distribution.
    // 3. The name of W. Randolph Franklin may not be used to endorse or promote products
    //    derived from this Software without specific prior written permission.
    //
    // THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED,
    // INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A
    // PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT
    // HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF
    // CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE
    // OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
    static constexpr double kPolygon[][2] = {
        {114.433722, 22.064310}, {114.009458, 22.182105}, {113.599275, 22.121763}, {113.583463, 22.176002}, {113.530900, 22.175318}, {113.529542, 22.210608},
        {113.613377, 22.227435}, {113.938514, 22.483714}, {114.043449, 22.500274}, {114.138506, 22.550640}, {114.222984, 22.550960}, {114.366803, 22.524255},
        {115.254019, 20.235733}, {121.456316, 26.504442}, {123.417261, 30.355685}, {124.289197, 39.761103}, {126.880509, 41.774504}, {127.887261, 41.370015},
        {128.214602, 41.965359}, {129.698745, 42.452788}, {130.766139, 42.668534}, {131.282487, 45.037051}, {133.142361, 44.842986}, {134.882453, 48.370596},
        {132.235531, 47.785403}, {130.980075, 47.804860}, {130.659026, 48.968383}, {127.860252, 50.043973}, {125.284310, 53.667091}, {120.619316, 53.100485},
        {119.403751, 50.105903}, {117.070862, 49.690388}, {115.586019, 47.995542}, {118.599613, 47.927785}, {118.260771, 46.707335}, {113.534759, 44.735134},
        {112.093739, 45.001999}, {111.431259, 43.489381}, {105.206324, 41.809510}, {96.485703, 42.778692},  {94.167961, 44.991668},  {91.130430, 45.192938},
        {90.694601, 47.754437},  {87.356293, 49.232005},  {85.375791, 48.263928},  {85.876055, 47.109272},  {82.935423, 47.285727},  {81.929808, 45.506317},
        {79.919457, 45.108122},  {79.841455, 42.178752},  {73.334917, 40.076332},  {73.241805, 39.062331},  {79.031902, 34.206413},  {78.738395, 31.578004},
        {80.715812, 30.453822},  {81.821692, 30.585965},  {85.501663, 28.208463},  {92.096061, 27.754241},  {94.699781, 29.357171},  {96.079442, 29.429559},
        {98.910308, 27.140660},  {97.404057, 24.494701},  {99.400021, 23.168966},  {100.697449, 21.475914}, {102.976870, 22.616482}, {105.476997, 23.244292},
        {108.565621, 20.907735}, {107.730505, 18.193406}, {110.669856, 17.754550},
    };

    if (lat <= 17.75455) {
        return true;
    }

    bool inside = false;
    for (size_t i = 0, j = std::size(kPolygon) - 1; i < std::size(kPolygon); j = i++) {
        const double lonI = kPolygon[i][0];
        const double latI = kPolygon[i][1];
        const double lonJ = kPolygon[j][0];
        const double latJ = kPolygon[j][1];
        if (((latI > lat) != (latJ > lat)) && (lon < (lonJ - lonI) * (lat - latI) / (latJ - latI) + lonI)) {
            inside = !inside;
        }
    }
    return !inside;
}

QGeoCoordinate wgs84ToGcj02Unchecked(const QGeoCoordinate& wgs84)
{
    const double lat = wgs84.latitude();
    const double lon = wgs84.longitude();
    const double dLat = gcj02TransformLat(lon - 105.0, lat - 35.0);
    const double dLon = gcj02TransformLon(lon - 105.0, lat - 35.0);

    const double radLat = lat * kPi / 180.0;
    const double magic = std::sin(radLat);
    const double magic2 = 1.0 - kGcj02Ee * magic * magic;
    const double sqrtMagic = std::sqrt(magic2);

    const double dLatDeg = (dLat * 180.0) / ((kGcj02A * (1.0 - kGcj02Ee)) / (magic2 * sqrtMagic) * kPi);
    const double dLonDeg = (dLon * 180.0) / (kGcj02A / (sqrtMagic * std::cos(radLat)) * kPi);

    return QGeoCoordinate(lat + dLatDeg, lon + dLonDeg, wgs84.altitude());
}

}  // namespace

QGeoCoordinate wgs84ToGcj02(const QGeoCoordinate& wgs84)
{
    if (!wgs84.isValid() || gcj02OutOfChina(wgs84.latitude(), wgs84.longitude())) {
        return wgs84;
    }
    return wgs84ToGcj02Unchecked(wgs84);
}

QGeoCoordinate gcj02ToWgs84(const QGeoCoordinate& gcj02)
{
    if (!gcj02.isValid()) {
        return gcj02;
    }

    // Cheap rejection for points that cannot be near the distortion region. Do not apply
    // the exact WGS polygon to the input here: a WGS point just inside the boundary can map
    // to a GCJ point outside the same polygon, which would stop the inverse before it starts.
    const double lat = gcj02.latitude();
    const double lon = gcj02.longitude();
    if (lat < 0.0 || lat > 60.0 || lon < 70.0 || lon > 140.0) {
        return gcj02;
    }

    // Iterate with the unchecked forward transform: using the public WGS->GCJ function
    // here can return its input unchanged when an intermediate point crosses the polygon
    // boundary, causing a false early stop.
    QGeoCoordinate wgs = gcj02;
    bool converged = false;
    for (int i = 0; i < 20; ++i) {
        const QGeoCoordinate transformed = wgs84ToGcj02Unchecked(wgs);
        const double dLat = gcj02.latitude() - transformed.latitude();
        const double dLon = gcj02.longitude() - transformed.longitude();
        wgs = QGeoCoordinate(wgs.latitude() + dLat, wgs.longitude() + dLon, gcj02.altitude());
        if (std::fabs(dLat) < 1e-10 && std::fabs(dLon) < 1e-10) {
            converged = true;
            break;
        }
    }

    // The polygon applies to WGS inputs. Use the inverted result for the region test so
    // clearly out-of-region points (for example Seoul) remain unchanged. If the inverse
    // did not converge, prefer the original coordinate over an unreliable estimate.
    if (!converged || gcj02OutOfChina(wgs.latitude(), wgs.longitude())) {
        return gcj02;
    }
    return wgs;
}

}  // namespace QGCGeo
