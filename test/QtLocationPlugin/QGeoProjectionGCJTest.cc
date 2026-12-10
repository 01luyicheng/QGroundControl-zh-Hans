#include "QGeoProjectionGCJTest.h"

#include <QtLocation/private/qgeocameradata_p.h>
#include <QtPositioning/QGeoCoordinate>

#include "QGeoProjectionGCJ.h"

namespace {

struct Projections
{
    QGeoProjectionGCJ gcj;
    QGeoProjectionWebMercator plain;
};

Projections _makeProjections(const QGeoCoordinate& center)
{
    QGeoCameraData camera;
    camera.setCenter(center);
    camera.setZoomLevel(15.0);
    camera.setBearing(0.0);
    camera.setTilt(0.0);

    Projections projections;
    projections.gcj.setViewportSize(QSize(1024, 768));
    projections.gcj.setCameraData(camera, true);
    projections.plain.setViewportSize(QSize(1024, 768));
    projections.plain.setCameraData(camera, true);
    return projections;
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
    const Projections projections = _makeProjections(beijing);

    const QGeoCoordinate back =
        projections.gcj.itemPositionToCoordinate(projections.gcj.coordinateToItemPosition(beijing));
    QVERIFY2(back.distanceTo(beijing) < 1.0,
             qPrintable(QStringLiteral("round trip error %1 m").arg(back.distanceTo(beijing))));
    QCOMPARE(back.altitude(), beijing.altitude());
}

// The compensation must actually move the item relative to a plain Web Mercator projection.
void QGeoProjectionGCJTest::_testInsideChinaOffsetIsApplied()
{
    const QGeoCoordinate beijing(39.9042, 116.4074);
    const Projections projections = _makeProjections(beijing);

    const QPointF compensated = _toPoint(projections.gcj.coordinateToItemPosition(beijing));
    const QPointF plain = _toPoint(projections.plain.coordinateToItemPosition(beijing));
    QVERIFY2(QLineF(compensated, plain).length() > 1.0,
             qPrintable(
                 QStringLiteral("GCJ-02 compensation is not visible: %1 px").arg(QLineF(compensated, plain).length())));
}

// Coordinates outside mainland China pass through unchanged.
void QGeoProjectionGCJTest::_testOutsideChinaNoOffset()
{
    const QGeoCoordinate newYork(40.7128, -74.0060);
    const Projections projections = _makeProjections(newYork);

    const QPointF compensated = _toPoint(projections.gcj.coordinateToItemPosition(newYork));
    const QPointF plain = _toPoint(projections.plain.coordinateToItemPosition(newYork));
    QVERIFY2(
        QLineF(compensated, plain).length() < 0.001,
        qPrintable(QStringLiteral("unexpected offset outside China: %1 px").arg(QLineF(compensated, plain).length())));

    const QGeoCoordinate back =
        projections.gcj.itemPositionToCoordinate(projections.gcj.coordinateToItemPosition(newYork));
    QVERIFY2(back.distanceTo(newYork) < 0.01,
             qPrintable(QStringLiteral("round trip error %1 m").arg(back.distanceTo(newYork))));
}

UT_REGISTER_TEST(QGeoProjectionGCJTest, TestLabel::Unit)
