#include "QGeoProjectionGCJTest.h"

#include <QtLocation/private/qgeocameradata_p.h>
#include <QtPositioning/QGeoCoordinate>

#include "QGeoProjectionGCJ.h"

namespace {

// QGeoProjection is neither copyable nor movable, so set the camera in place.
void _setCamera(QGeoProjection& projection, const QGeoCoordinate& center)
{
    QGeoCameraData camera;
    camera.setCenter(center);
    camera.setZoomLevel(15.0);
    camera.setBearing(0.0);
    camera.setTilt(0.0);

    projection.setViewportSize(QSize(1024, 768));
    projection.setCameraData(camera, true);
}

QPointF _toPoint(const QDoubleVector2D& vector)
{
    return QPointF(vector.x(), vector.y());
}

}  // namespace

// Item positions must map back to the original WGS-84 coordinate.
void QGeoProjectionGCJTest::_testInsideChinaRoundTrip()
{
    const QGeoCoordinate beijing(39.9042, 116.4074);
    QGeoProjectionGCJ gcj;
    _setCamera(gcj, beijing);

    // Item positions are 2D, so only the horizontal position round-trips.
    const QGeoCoordinate back = gcj.itemPositionToCoordinate(gcj.coordinateToItemPosition(beijing));
    QVERIFY(back.isValid());
    QVERIFY2(back.distanceTo(beijing) < 1.0,
             qPrintable(QStringLiteral("round trip error %1 m").arg(back.distanceTo(beijing))));
}

// The compensation must actually move the item relative to a plain Web Mercator projection.
void QGeoProjectionGCJTest::_testInsideChinaOffsetIsApplied()
{
    const QGeoCoordinate beijing(39.9042, 116.4074);
    QGeoProjectionGCJ gcj;
    QGeoProjectionWebMercator plain;
    _setCamera(gcj, beijing);
    _setCamera(plain, beijing);

    const QPointF compensated = _toPoint(gcj.coordinateToItemPosition(beijing));
    const QPointF plainItem = _toPoint(plain.coordinateToItemPosition(beijing));
    QVERIFY2(
        QLineF(compensated, plainItem).length() > 1.0,
        qPrintable(
            QStringLiteral("GCJ-02 compensation is not visible: %1 px").arg(QLineF(compensated, plainItem).length())));
}

// Coordinates outside mainland China pass through unchanged.
void QGeoProjectionGCJTest::_testOutsideChinaNoOffset()
{
    const QGeoCoordinate newYork(40.7128, -74.0060);
    QGeoProjectionGCJ gcj;
    QGeoProjectionWebMercator plain;
    _setCamera(gcj, newYork);
    _setCamera(plain, newYork);

    const QPointF compensated = _toPoint(gcj.coordinateToItemPosition(newYork));
    const QPointF plainItem = _toPoint(plain.coordinateToItemPosition(newYork));
    QVERIFY2(
        QLineF(compensated, plainItem).length() < 0.001,
        qPrintable(
            QStringLiteral("unexpected offset outside China: %1 px").arg(QLineF(compensated, plainItem).length())));

    const QGeoCoordinate back = gcj.itemPositionToCoordinate(gcj.coordinateToItemPosition(newYork));
    QVERIFY2(back.distanceTo(newYork) < 0.01,
             qPrintable(QStringLiteral("round trip error %1 m").arg(back.distanceTo(newYork))));
}

UT_REGISTER_TEST(QGeoProjectionGCJTest, TestLabel::Unit)
