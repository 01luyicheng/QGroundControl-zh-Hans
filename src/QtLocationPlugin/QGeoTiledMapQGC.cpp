#include "QGeoTiledMapQGC.h"

#include <QtLocation/private/qgeomaptype_p.h>
#include <QtLocation/private/qgeotiledmap_p_p.h>

#include "QGeoProjectionGCJ.h"
#include "QGCLoggingCategory.h"
#include "QGeoTiledMappingManagerEngineQGC.h"

QGC_LOGGING_CATEGORY(QGeoTiledMapQGCLog, "QtLocationPlugin.QGeoTiledMapQGC")

/// Keeps the map projection in sync with the active provider: AMap tiles are
/// GCJ-02, every other provider is WGS-84.
class QGeoTiledMapQGCPrivate : public QGeoTiledMapPrivate
{
public:
    explicit QGeoTiledMapQGCPrivate(QGeoTiledMappingManagerEngine* engine)
        : QGeoTiledMapPrivate(engine)
    {
    }

protected:
    void changeActiveMapType(const QGeoMapType& mapType) override;

private:
    void _setGcjProjection(bool gcj);

    bool _gcj = false;
};

void QGeoTiledMapQGCPrivate::changeActiveMapType(const QGeoMapType& mapType)
{
    // AMap (and its road/satellite variants) serves GCJ-02 tiles.
    _setGcjProjection(mapType.name().startsWith(QLatin1String("AMap")));
    QGeoTiledMapPrivate::changeActiveMapType(mapType);
}

void QGeoTiledMapQGCPrivate::_setGcjProjection(bool gcj)
{
    if (gcj == _gcj) {
        return;
    }
    _gcj = gcj;

    QGeoProjection* old = m_geoProjection;
    m_geoProjection = gcj ? new QGeoProjectionGCJ() : new QGeoProjectionWebMercator();
    delete old;

    // Re-apply the current camera state to the replacement projection.
    m_geoProjection->setViewportSize(m_viewportSize);
    m_geoProjection->setCameraData(m_cameraData, true);
    m_geoProjection->setVisibleArea(m_visibleArea);
    updateScene();
}

QGeoTiledMapQGC::QGeoTiledMapQGC(QGeoTiledMappingManagerEngineQGC* engine, QObject* parent)
    : QGeoTiledMap(*new QGeoTiledMapQGCPrivate(engine), engine, parent)
{
    qCDebug(QGeoTiledMapQGCLog) << this;
}

QGeoTiledMapQGC::~QGeoTiledMapQGC()
{
    qCDebug(QGeoTiledMapQGCLog) << this;
}

QGeoMap::Capabilities QGeoTiledMapQGC::capabilities() const
{
    return Capabilities(SupportsVisibleRegion
                        | SupportsAnchoringCoordinate
                        | SupportsVisibleArea);
}

/*void QGeoTiledMapQGC::evaluateCopyrights(const QSet<QGeoTileSpec>& visibleTiles)
{
    if (visibleTiles.isEmpty()) {
        return;
    }

    const QGeoTileSpec tile = *(visibleTiles.constBegin());

    const MapProvider* const provider = getProviderFromQtMapId(tile.mapId());

    if (provider) {
        emit copyrightsChanged(provider->copyright());
    }
}*/
