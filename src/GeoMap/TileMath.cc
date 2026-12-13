#include "TileMath.h"

#include <algorithm>
#include <atomic>
#include <cmath>

#include <QtCore/QDebug>
#include <QtCore/QtMath>

#include "QGCGeo.h"

namespace TileMath {

namespace {

std::atomic<bool> s_gcjOffsetEnabled{false};

}  // namespace

void setGcjOffsetEnabled(bool enabled)
{
    s_gcjOffsetEnabled.store(enabled, std::memory_order_relaxed);
}

bool gcjOffsetEnabled()
{
    return s_gcjOffsetEnabled.load(std::memory_order_relaxed);
}

QDebug operator<<(QDebug debug, const TileKey& key)
{
    const QDebugStateSaver saver(debug);
    debug.nospace() << key.zoom << '/' << key.x << '/' << key.y;
    return debug;
}

double worldSize()
{
    return 2.0 * M_PI * kEarthRadius;
}

QPointF geoToWorld(const QGeoCoordinate& coord)
{
    // GCJ-02 imagery is offset from WGS-84: project into the tiles' datum. Outside
    // mainland China the conversion is a no-op.
    const QGeoCoordinate projected = gcjOffsetEnabled() ? QGCGeo::wgs84ToGcj02(coord) : coord;
    const double lat = std::clamp(projected.latitude(), -kMaxLatitude, kMaxLatitude);
    const double x = qDegreesToRadians(projected.longitude()) * kEarthRadius;
    const double y = std::log(std::tan(M_PI_4 + qDegreesToRadians(lat) / 2.0)) * kEarthRadius;
    return QPointF(x, y);
}

QGeoCoordinate worldToGeo(const QPointF& world)
{
    const double lon = (wrapWorldX(world.x()) / worldSize()) * 360.0;
    const double lat = qRadiansToDegrees(2.0 * std::atan(std::exp(world.y() / kEarthRadius)) - M_PI_2);
    const QGeoCoordinate geo(lat, lon, 0);
    return gcjOffsetEnabled() ? QGCGeo::gcj02ToWgs84(geo) : geo;
}

double mercatorScale(double latitude)
{
    const double lat = std::clamp(latitude, -kMaxLatitude, kMaxLatitude);
    return 1.0 / std::cos(qDegreesToRadians(lat));
}

bool isValidKey(const TileKey& key)
{
    if ((key.zoom < kMinZoom) || (key.zoom > kMaxZoom)) {
        return false;
    }
    const int tilesAtZoom = 1 << key.zoom;
    return (key.x >= 0) && (key.x < tilesAtZoom) && (key.y >= 0) && (key.y < tilesAtZoom);
}

TileKey canonicalKey(const TileKey& key)
{
    const int tilesAtZoom = 1 << std::clamp(key.zoom, kMinZoom, kMaxZoom);
    return TileKey{((key.x % tilesAtZoom) + tilesAtZoom) % tilesAtZoom, key.y, key.zoom};
}

double wrapWorldX(double worldX)
{
    const double half = worldSize() / 2.0;
    if ((worldX >= -half) && (worldX <= half)) {
        return worldX;
    }
    return std::remainder(worldX, worldSize());
}

double unwrapWorldX(double worldX, double referenceX)
{
    return referenceX + std::remainder(worldX - referenceX, worldSize());
}

double tileSpanAtZoom(int zoom)
{
    return worldSize() / static_cast<double>(1 << std::clamp(zoom, kMinZoom, kMaxZoom));
}

QPointF tileMinCorner(const TileKey& key)
{
    const double span = tileSpanAtZoom(key.zoom);
    const double half = worldSize() / 2.0;
    const double minX = -half + (key.x * span);
    const double minY = half - ((key.y + 1) * span);
    return QPointF(minX, minY);
}

TileKey tileForWorld(const QPointF& world, int zoom)
{
    const int clampedZoom = std::clamp(zoom, kMinZoom, kMaxZoom);
    const double span = tileSpanAtZoom(clampedZoom);
    const double half = worldSize() / 2.0;
    const int tileCount = 1 << clampedZoom;

    const double x = std::clamp(world.x(), -half, half);
    const double y = std::clamp(world.y(), -half, half);

    TileKey key;
    key.zoom = clampedZoom;
    key.x = std::clamp(static_cast<int>(std::floor((x + half) / span)), 0, tileCount - 1);
    key.y = std::clamp(static_cast<int>(std::floor((half - y) / span)), 0, tileCount - 1);
    return key;
}

TileKey unwrappedTileForWorld(const QPointF& world, int zoom)
{
    const int clampedZoom = std::clamp(zoom, kMinZoom, kMaxZoom);
    const double span = tileSpanAtZoom(clampedZoom);
    const double half = worldSize() / 2.0;
    TileKey key = tileForWorld(world, clampedZoom);
    key.x = static_cast<int>(std::floor((world.x() + half) / span));
    return key;
}

double metersPerPixelAtZoom(int zoom)
{
    return tileSpanAtZoom(zoom) / static_cast<double>(kTilePixels);
}

int zoomForMetersPerPixel(double metersPerPixel)
{
    if (metersPerPixel <= 0.0) {
        return kMaxZoom;
    }
    const double zoomExact = std::log2(metersPerPixelAtZoom(kMinZoom) / metersPerPixel);
    return std::clamp(static_cast<int>(std::ceil(zoomExact)), kMinZoom, kMaxZoom);
}

}  // namespace TileMath
