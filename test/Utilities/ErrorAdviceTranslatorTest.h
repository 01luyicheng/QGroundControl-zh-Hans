#pragma once

#include "UnitTest.h"

class ErrorAdviceTranslatorTest : public UnitTest
{
    Q_OBJECT

private slots:
    void _testLocaleGate();
    void _testExactMatches();
    void _testRegexMatches();
    void _testUnmatchedPassesThrough();
    void _testCorpusLoaded();
    void _testAdviceFields();
    void _testRawTextUnchanged();
    void _testArmingPrefixSwap();

protected:
    void init() override;
    void cleanup() override;
};
