#pragma once

#include "UnitTest.h"

class ParamZhTranslatorTest : public UnitTest
{
    Q_OBJECT

private slots:
    void _testLocaleGate();
    void _testExactMatch();
    void _testAliasMatch();
    void _testUnknownPassesThrough();
    void _testNullAndEmptyNameSafe();
    void _testVehicleFilter();
    void _testEnumAndBitmaskUntouched();
    void _testIdempotent();
    void _testDictionaryResource();
    void _testEnumDisplayLabels();
    void _testEnumPartialCoverage();
    void _testBitmaskDisplayLabels();
    void _testDisplayLocaleGate();
    void _testFactDisplayProperties();
    void _testMachineTranslationMarker();

protected:
    void init() override;
    void cleanup() override;
};
