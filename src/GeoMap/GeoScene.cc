/****************************************************************************
 *
 * (c) 2009-2024 QGROUNDCONTROL PROJECT <http://www.qgroundcontrol.org>
 *
 * QGroundControl is licensed according to the terms in the file
 * COPYING.md in the root of the source code directory.
 *
 ****************************************************************************/

#include "GeoScene.h"

#include <cmath>

#include "GeoMapCamera.h"
#include "Geodesy.h"
#include "QGCLoggingCategory.h"
#include "TileMath.h"

QGC_LOGGING_CATEGORY(GeoMapGeoSceneLog, "GeoMap.GeoScene")

namespace {

/// Providers whose tiles are indexed in GCJ-02 ("Mars coordinates")
bool providerUsesGcj02(const QString& mapType)
{
    return mapType.startsWith(QStringLiteral("AMap"), Qt::CaseInsensitive);
}

}  // namespace

GeoScene::GeoScene(QObject* parent)
    : QObject(parent)
{}

void GeoScene::setMapType(const QString& mapType)
{
    if (mapType == _mapType) {
        return;
    }
    _mapType = mapType;
    const Datum datum = providerUsesGcj02(_mapType) ? Datum::Gcj02 : Datum::Wgs84;
    const bool datumChangedNow = (datum != _datum);
    _datum = datum;
    qCDebug(GeoMapGeoSceneLog) << "mapType" << _mapType << "datum" << (isGcj02() ? "GCJ-02" : "WGS-84");
    emit mapTypeChanged();
    if (!datumChangedNow) {
        return;
    }
    if (_camera) {
        // The camera's world grid changes with the datum while its logical center holds
        _camera->setDatum(_datum);
        if (_camera->isPositioned()) {
            // The old scene origin is on the previous datum's grid: anchor on the new one
            _origin = _camera->centerWorld();
            _originSet = true;
            emit sceneOriginChanged();
        }
    }
    emit datumChanged();
}

void GeoScene::setCamera(GeoMapCamera* camera)
{
    if (camera == _camera) {
        return;
    }
    qCDebug(GeoMapGeoSceneLog) << "camera" << (camera ? "set" : "cleared");
    if (_camera) {
        disconnect(_camera, nullptr, this, nullptr);
    }
    _camera = camera;
    _originSet = false;  // new camera anchors fresh; a stale origin breaks float precision silently

    if (_camera) {
        // Match the camera's world grid to this scene's datum before reading its center
        _camera->setDatum(_datum);
        connect(_camera, &GeoMapCamera::centerChanged, this, &GeoScene::_maybeReanchor);
        connect(_camera, &QObject::destroyed, this, [this] {
            _camera = nullptr;
            _originSet = false;
            emit cameraChanged();
        });
        // Anchor before announcing: cameraChanged listeners must never see an
        // origin inconsistent with the new camera
        _maybeReanchor();
    }
    emit cameraChanged();
}

qreal GeoScene::verticalScale() const
{
    return TileMath::mercatorScale(TileMath::worldToGeo(_origin).latitude());
}

void GeoScene::setTerrainScale(qreal scale)
{
    if (qFuzzyCompare(scale, _terrainScale)) {
        return;
    }
    _terrainScale = scale;
    emit terrainScaleChanged();
}

void GeoScene::setContent3D(QObject* node)
{
    if (node == _content3D) {
        return;
    }
    qCDebug(GeoMapGeoSceneLog) << "content3D" << (node ? "set" : "cleared");
    if (_content3D) {
        disconnect(_content3D, nullptr, this, nullptr);
    }
    _content3D = node;
    if (_content3D) {
        connect(_content3D, &QObject::destroyed, this, [this] {
            _content3D = nullptr;
            emit content3DChanged();
        });
    }
    emit content3DChanged();
}

QPointF GeoScene::nearestWorld(const QPointF& world) const
{
    if (!_originSet) {
        return world;
    }
    return QPointF(TileMath::unwrapWorldX(world.x(), _origin.x()), world.y());
}

QPointF GeoScene::projectedWorldFor(const QGeoCoordinate& coordinate) const
{
    const QGeoCoordinate displayCoordinate = isGcj02() ? Geodesy::wgs84ToGcj02(coordinate) : coordinate;
    return TileMath::geoToWorld(displayCoordinate);
}

QPointF GeoScene::worldFor(const QGeoCoordinate& coordinate) const
{
    return nearestWorld(projectedWorldFor(coordinate));
}

QGeoCoordinate GeoScene::coordinateForWorld(const QPointF& displayWorld) const
{
    const QGeoCoordinate displayCoordinate = TileMath::worldToGeo(displayWorld);
    return isGcj02() ? Geodesy::gcj02ToWgs84(displayCoordinate) : displayCoordinate;
}

QVector3D GeoScene::scenePositionFor(const QGeoCoordinate& coordinate) const
{
    const QPointF world = worldFor(coordinate);
    const double altitude = std::isfinite(coordinate.altitude()) ? coordinate.altitude() : 0.0;
    return QVector3D(static_cast<float>(world.x() - _origin.x()), static_cast<float>(world.y() - _origin.y()), static_cast<float>(altitude * verticalScale()));
}

QVariant GeoScene::screenPositionFor(const QGeoCoordinate& coordinate) const
{
    if (!_camera) {
        return {};
    }
    const QPointF world = worldFor(coordinate);
    const double altitude = std::isfinite(coordinate.altitude()) ? coordinate.altitude() : 0.0;
    const auto screen = _camera->worldToScreen(world, altitude * verticalScale() * _terrainScale);
    return screen ? QVariant(*screen) : QVariant();
}

QGeoCoordinate GeoScene::centerForCoordinateAtScreenPoint(const QGeoCoordinate& coordinate, const QPointF& screenPos, double centerElevation) const
{
    if (!_camera) {
        return {};
    }
    const double altitude = std::isfinite(coordinate.altitude()) ? coordinate.altitude() : 0.0;
    const double pivotElevation = std::isfinite(centerElevation) ? centerElevation * verticalScale() * _terrainScale : centerElevation;
    return _camera->centerForCoordinateAtScreenPoint(coordinate, screenPos, altitude * verticalScale() * _terrainScale, pivotElevation);
}

void GeoScene::_maybeReanchor()
{
    if (!_camera) {
        return;
    }
    const QPointF cameraWorld = _camera->centerWorld();
    if (_originSet) {
        const QPointF offset = cameraWorld - _origin;
        if (QPointF::dotProduct(offset, offset) < (kReanchorDistance * kReanchorDistance)) {
            return;
        }
    }
    _origin = cameraWorld;
    _originSet = true;
    qCDebug(GeoMapGeoSceneLog) << "scene origin re-anchored to" << _origin;
    emit sceneOriginChanged();
}
