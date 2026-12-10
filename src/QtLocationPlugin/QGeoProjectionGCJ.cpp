#include "QGeoProjectionGCJ.h"

#include "QGCGeo.h"

QGeoCoordinate QGeoProjectionGCJ::itemPositionToCoordinate(const QDoubleVector2D& pos, bool clipToViewport) const
{
    // The tile under the position is GCJ-02: convert back to the WGS-84 the rest
    // of QGC (and the vehicle) uses.
    return QGCGeo::gcj02ToWgs84(QGeoProjectionWebMercator::itemPositionToCoordinate(pos, clipToViewport));
}

QDoubleVector2D QGeoProjectionGCJ::coordinateToItemPosition(const QGeoCoordinate& coordinate, bool clipToViewport) const
{
    // Map items carry WGS-84 coordinates; draw them at the matching GCJ-02 tile.
    return QGeoProjectionWebMercator::coordinateToItemPosition(QGCGeo::wgs84ToGcj02(coordinate), clipToViewport);
}
