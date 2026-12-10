#pragma once

#include <QtLocation/private/qgeoprojection_p.h>

/// \brief Web Mercator projection that converts between WGS-84 and GCJ-02.
///
/// Chinese map providers (AMap, Tencent, ...) serve tiles in GCJ-02 while the
/// vehicle and the rest of QGC work in WGS-84. When such a provider is active
/// the map items (vehicle, mission items, fences, ...) must be drawn at the
/// GCJ-02 position over the GCJ-02 tiles, and map clicks must be converted back
/// to WGS-84 before they reach the vehicle.
///
/// Only the coordinate <-> item position conversion is overridden: the tile
/// grid itself is still the standard Web Mercator grid, so tile placement and
/// camera behavior are unaffected. Coordinates outside mainland China pass
/// through unchanged (see QGCGeo::wgs84ToGcj02).
class QGeoProjectionGCJ : public QGeoProjectionWebMercator
{
public:
    QGeoProjectionGCJ() = default;
    ~QGeoProjectionGCJ() override = default;

    QGeoCoordinate itemPositionToCoordinate(const QDoubleVector2D& pos, bool clipToViewport = true) const override;
    QDoubleVector2D coordinateToItemPosition(const QGeoCoordinate& coordinate,
                                             bool clipToViewport = true) const override;
};
