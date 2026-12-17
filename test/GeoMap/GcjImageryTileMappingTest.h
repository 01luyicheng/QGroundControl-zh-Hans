#pragma once

#include "UnitTest.h"

class GcjImageryTileMappingTest : public UnitTest
{
    Q_OBJECT

private slots:
    void _disabledAndUnsupportedAreIdentity();
    void _outsideRegionIsIdentity();
    void _mainlandCentersUseNearbyPhysicalTile();
    void _invalidKeyIsIdentity();
};
