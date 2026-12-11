#include "AMapProvider.h"

QString AMapProvider::_getURL(int x, int y, int zoom) const
{
    // https://{webrd|webst}0{1-4}.is.autonavi.com/appmaptile?lang=zh_cn&size=1&scale=1&style={6|7}&x={x}&y={y}&z={z}
    // 无需 API Key，高德官方免费瓦片服务；webrd 服务街道图（style=7），webst 服务卫星图（style=6）
    const QString url =
        QStringLiteral("https://%1%2.is.autonavi.com/appmaptile?lang=zh_cn&size=1&scale=1&style=%3&x=%4&y=%5&z=%6");
    return url.arg(_serverPrefix).arg(_getServerNum(x, y, 4) + 1).arg(_styleCode).arg(x).arg(y).arg(zoom);
}
