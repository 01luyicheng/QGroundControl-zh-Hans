#pragma once

#include <QtCore/QObject>

#include "MapProvider.h"

static constexpr const quint32 AVERAGE_AMAP_ROAD_MAP = QGC_AVERAGE_TILE_SIZE;
static constexpr const quint32 AVERAGE_AMAP_SAT_MAP = QGC_AVERAGE_TILE_SIZE;

// 高德（AMap）瓦片图源。免 API Key，大陆境内可直连
//   街道图：https://webrd0{1..4}.is.autonavi.com/appmaptile?lang=zh_cn&size=1&scale=1&style=7&x={x}&y={y}&z={z}
//   卫星图：https://webst0{1..4}.is.autonavi.com/appmaptile?lang=zh_cn&size=1&scale=1&style=6&x={x}&y={y}&z={z}
// 两种瓦片由不同服务器提供：webrd 只服务 style=7（街道），webst 只服务 style=6（卫星）；
// 用错服务器会返回 404。使用 https 以兼容移动端的明文流量限制。
// 注：高德瓦片采用 GCJ-02 坐标系，与 QGC 其余管线的 WGS-84 存在数百米偏移；
// 显示层已按 mapType 选择基准对齐叠加物（见 GeoScene/GeoMapCamera）；3D 地形/DEM 与
// OSM 建筑仍按 WGS-84 查询，可能有数据位置偏移。
class AMapProvider : public MapProvider
{
protected:
    AMapProvider(const QString& mapName, const QString& referrer, const QString& imageFormat, quint32 averageSize, MapProvider::MapStyle mapStyle, const QString& serverPrefix,
                 const QString& styleCode)
        : MapProvider(mapName, referrer, imageFormat, averageSize, mapStyle)
        , _serverPrefix(serverPrefix)
        , _styleCode(styleCode)
    {}

public:
    /// webrd / webst stop at level 18: z19 and z20 answer 200 with a small placeholder image
    /// (measured 2026-12-30), which would drape as a blank tile
    int maximumZoom() const final { return 18; }

private:
    QString _getURL(int x, int y, int zoom) const final;

    const QString _serverPrefix;
    const QString _styleCode;
};

class AMapRoadProvider : public AMapProvider
{
public:
    // Provider names are persisted in settings and parsed as "<provider> <type>",
    // so they must stay untranslated identifiers like the other providers.
    AMapRoadProvider()
        : AMapProvider(QStringLiteral("AMap Road"), QStringLiteral("https://www.amap.com/"), QStringLiteral("png"), AVERAGE_AMAP_ROAD_MAP, MapProvider::StreetMap,
                       QStringLiteral("webrd"), QStringLiteral("7"))
    {}
};

class AMapSatelliteProvider : public AMapProvider
{
public:
    AMapSatelliteProvider()
        : AMapProvider(QStringLiteral("AMap Satellite"), QStringLiteral("https://www.amap.com/"), QStringLiteral("jpg"), AVERAGE_AMAP_SAT_MAP, MapProvider::SatelliteMapDay,
                       QStringLiteral("webst"), QStringLiteral("6"))
    {}
};
