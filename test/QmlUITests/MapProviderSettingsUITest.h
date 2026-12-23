#pragma once

#include <QtCore/QVariant>

#include "QmlUITestBase.h"

/// UI tests for the AMap GCJ-02 offset help on the Maps settings page.
///
/// The Map Provider group offers either a one-click switch to TianDiTu
/// satellite (when a key is stored) or a button that opens the Tokens section
/// to enter one. These tests drive the real settings page and assert both the
/// button visibility conditions and the provider/type written by the switch.
class MapProviderSettingsUITest : public QmlUITestBase
{
    Q_OBJECT

public:
    MapProviderSettingsUITest() = default;

private slots:
    void init() override;
    void cleanup() override;
    void _testSwitchButtonShownWithTokenAndSwitchesProvider();
    void _testTokenHelpButtonShownWithoutTokenAndOpensTokens();

private:
    QVariant _savedToken;
    QVariant _savedProvider;
    QVariant _savedType;
};
