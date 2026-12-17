/****************************************************************************
 *
 * (c) 2009-2024 QGROUNDCONTROL PROJECT <http://www.qgroundcontrol.org>
 *
 * QGroundControl is licensed according to the terms in the file
 * COPYING.md in the root of the source code directory.
 *
 ****************************************************************************/

#include "GcjImageryTileMapping.h"

#include <QtPositioning/QGeoCoordinate>

#include "QGCGeo.h"
#include "TileMath.h"

namespace GcjImageryTileMapping {

bool isOptInEnabled()
{
    return qEnvironmentVariableIntValue(kOptInEnvironmentVariable) == 1;
}

bool isSupportedMapType(QStringView mapType)
{
    return (mapType == QStringLiteral("AMap Satellite")) || (mapType == QStringLiteral("AMap Road"));
}

TileMath::TileKey physicalTileKey(QStringView mapType, const TileMath::TileKey& logicalKey, bool enabled)
{
    if (!enabled || !isSupportedMapType(mapType) || !TileMath::isValidKey(logicalKey)) {
        return logicalKey;
    }

    const QGeoCoordinate center =
        TileMath::worldToGeo(TileMath::tileMinCorner(logicalKey) + QPointF(TileMath::tileSpanAtZoom(logicalKey.zoom) / 2.0, -TileMath::tileSpanAtZoom(logicalKey.zoom) / 2.0));
    const QGeoCoordinate gcjCenter = QGCGeo::wgs84ToGcj02(center);
    if (!gcjCenter.isValid()) {
        return logicalKey;
    }

    TileMath::TileKey physicalKey = TileMath::tileForWorld(TileMath::geoToWorld(gcjCenter), logicalKey.zoom);
    physicalKey.zoom = logicalKey.zoom;
    return physicalKey;
}

}  // namespace GcjImageryTileMapping
