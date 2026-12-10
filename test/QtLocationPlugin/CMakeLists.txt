# ============================================================================
# QtLocationPlugin Unit Tests
# Tests for tile cache database operations
# ============================================================================

target_sources(
    QGCUnitTests
    PRIVATE
        MapProviderTest.cc
        MapProviderTest.h
        QGeoMapReplyQGCTest.cc
        QGeoMapReplyQGCTest.h
        QGCMapEngineManagerArchiveTest.cc
        QGCMapEngineManagerArchiveTest.h
        QGCCachedTileSetTest.cc
        QGCCachedTileSetTest.h
        QGCCacheWorkerTest.cc
        QGCCacheWorkerTest.h
        QGCTileCacheDatabaseTest.cc
        QGCTileCacheDatabaseTest.h
        QGCTileSetTest.cc
        QGCTileSetTest.h
        QGeoProjectionGCJTest.cc
        QGeoProjectionGCJTest.h
        UrlFactoryTest.cc
        UrlFactoryTest.h
)

target_include_directories(QGCUnitTests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

# The GCJ-02 projection derives from Qt's private QGeoProjectionWebMercator.
target_link_libraries(QGCUnitTests PRIVATE Qt6::LocationPrivate)

add_qgc_test(MapProviderTest LABELS Unit)
add_qgc_test(QGeoProjectionGCJTest LABELS Unit)
add_qgc_test(QGeoMapReplyQGCTest LABELS Unit)
add_qgc_test(QGCCacheWorkerTest LABELS Unit)
add_qgc_test(QGCCachedTileSetTest LABELS Unit)
add_qgc_test(QGCMapEngineManagerArchiveTest LABELS Unit RESOURCE_LOCK TempFiles)
add_qgc_test(QGCTileCacheDatabaseTest LABELS Unit)
add_qgc_test(QGCTileSetTest LABELS Unit)
add_qgc_test(UrlFactoryTest LABELS Unit)
