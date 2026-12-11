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
// 注：高德瓦片采用 GCJ-02 坐标系；Amap 地图激活时 QGeoProjectionGCJ 负责叠加物与点击的坐标补偿。
class AMapProvider : public MapProvider
{
protected:
    AMapProvider(const QString& mapName, const QString& referrer, const QString& imageFormat, quint32 averageSize,
                 MapProvider::MapStyle mapStyle, const QString& serverPrefix, const QString& styleCode)
        : MapProvider(mapName, referrer, imageFormat, averageSize, mapStyle)
        , _serverPrefix(serverPrefix)
        , _styleCode(styleCode)
    {}

private:
    QString _getURL(int x, int y, int zoom) const final;

    const QString _serverPrefix;
    const QString _styleCode;
};

class AMapRoadProvider : public AMapProvider
{
public:
    AMapRoadProvider()
        : AMapProvider(QObject::tr("AMap Road"), QStringLiteral("https://www.amap.com/"), QStringLiteral("png"),
                       AVERAGE_AMAP_ROAD_MAP, MapProvider::StreetMap, QStringLiteral("webrd"), QStringLiteral("7"))
    {}
};

class AMapSatelliteProvider : public AMapProvider
{
public:
    AMapSatelliteProvider()
        : AMapProvider(QObject::tr("AMap Satellite"), QStringLiteral("https://www.amap.com/"), QStringLiteral("jpg"),
                       AVERAGE_AMAP_SAT_MAP, MapProvider::SatelliteMapDay, QStringLiteral("webst"), QStringLiteral("6"))
    {}
};
