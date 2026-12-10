#pragma once

#include "UnitTest.h"

class QGeoProjectionGCJTest : public UnitTest
{
    Q_OBJECT

private slots:
    void _testInsideChinaRoundTrip();
    void _testInsideChinaOffsetIsApplied();
    void _testOutsideChinaNoOffset();
};
