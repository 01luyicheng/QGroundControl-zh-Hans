#include "AMapProvider.h"

QString AMapProvider::_getURL(int x, int y, int zoom) const
{
    // https://{webrd|webst}0{1-4}.is.autonavi.com/appmaptile?lang=zh_cn&size=1&scale=1&style={6|7}&x={x}&y={y}&z={z}
    // 无需 API Key，高德官方免费瓦片服务；webrd 服务街道图（style=7），webst 服务卫星图（style=6）
    // 主机名必须两位编号（webrd01…webrd04）；webrd1 这种一位编号不解析。
    const QString host = _serverPrefix + QStringLiteral("0") + QString::number(_getServerNum(x, y, 4) + 1);
    const QString url =
        QStringLiteral("https://%1.is.autonavi.com/appmaptile?lang=zh_cn&size=1&scale=1&style=%2&x=%3&y=%4&z=%5");
    return url.arg(host).arg(_styleCode).arg(x).arg(y).arg(zoom);
}
