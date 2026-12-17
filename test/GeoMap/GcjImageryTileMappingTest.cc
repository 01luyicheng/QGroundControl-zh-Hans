#include "GcjImageryTileMappingTest.h"

#include <algorithm>
#include <cstdlib>

#include <QtCore/QPointF>

#include "GcjImageryTileMapping.h"
#include "TileMath.h"

using namespace GcjImageryTileMapping;
using namespace TileMath;

namespace {

TileKey keyForCoordinate(double latitude, double longitude, int zoom)
{
    return tileForWorld(geoToWorld(QGeoCoordinate(latitude, longitude)), zoom);
}

int tileDistance(const TileKey& a, const TileKey& b)
{
    return std::max(std::abs(a.x - b.x), std::abs(a.y - b.y));
}

}  // namespace

void GcjImageryTileMappingTest::_disabledAndUnsupportedAreIdentity()
{
    const TileKey beijing = keyForCoordinate(39.9042, 116.4074, 18);
    QCOMPARE(physicalTileKey(QStringLiteral("AMap Satellite"), beijing, false), beijing);
    QCOMPARE(physicalTileKey(QStringLiteral("AMap Road"), beijing, false), beijing);
    QCOMPARE(physicalTileKey(QStringLiteral("Bing Satellite"), beijing, true), beijing);
    QCOMPARE(physicalTileKey(QString(), beijing, true), beijing);
}

void GcjImageryTileMappingTest::_outsideRegionIsIdentity()
{
    for (const QGeoCoordinate& coordinate : {
             QGeoCoordinate(37.5665, 126.9780),  // Seoul
             QGeoCoordinate(35.6762, 139.6503),  // Tokyo
             QGeoCoordinate(22.3193, 114.1694),  // Hong Kong is excluded by the reference polygon
             QGeoCoordinate(48.2082, 16.3738),   // Vienna
         }) {
        const TileKey key = keyForCoordinate(coordinate.latitude(), coordinate.longitude(), 12);
        QCOMPARE(physicalTileKey(QStringLiteral("AMap Satellite"), key, true), key);
    }
}

void GcjImageryTileMappingTest::_mainlandCentersUseNearbyPhysicalTile()
{
    for (const QGeoCoordinate& coordinate : {
             QGeoCoordinate(39.9042, 116.4074),  // Beijing
             QGeoCoordinate(31.2304, 121.4737),  // Shanghai
             QGeoCoordinate(43.8256, 87.6168),   // Urumqi
         }) {
        const TileKey logical = keyForCoordinate(coordinate.latitude(), coordinate.longitude(), 18);
        const TileKey physical = physicalTileKey(QStringLiteral("AMap Satellite"), logical, true);
        QVERIFY(isValidKey(physical));
        QCOMPARE(physical.zoom, logical.zoom);
        // At z18 the GCJ offset spans only a handful of 256 px tiles.
        QVERIFY(tileDistance(logical, physical) <= 8);
    }
}

void GcjImageryTileMappingTest::_invalidKeyIsIdentity()
{
    const TileKey invalid{-1, 0, 18};
    QCOMPARE(physicalTileKey(QStringLiteral("AMap Satellite"), invalid, true), invalid);
}

UT_REGISTER_TEST_LIGHTWEIGHT(GcjImageryTileMappingTest, TestLabel::Unit)
