#include "MapProviderSettingsUITest.h"

#include <QtQuick/QQuickItem>
#include <QtQuick/QQuickWindow>
#include <QtTest/QTest>

#include "AppSettings.h"
#include "Fact.h"
#include "FlightMapSettings.h"
#include "SettingsManager.h"

UT_REGISTER_TEST(MapProviderSettingsUITest, TestLabel::Integration)

namespace {

constexpr const char* kSwitchButton = "amapSwitchToTianDiTuButton";
constexpr const char* kEnterTokenButton = "amapEnterTianDiTuTokenButton";
constexpr const char* kMapsPage = "settingsPage_Maps";

}  // namespace

void MapProviderSettingsUITest::init()
{
    UnitTest::init();

    AppSettings* const appSettings = SettingsManager::instance()->appSettings();
    FlightMapSettings* const flightMap = SettingsManager::instance()->flightMapSettings();

    _savedToken = appSettings->tiandituToken()->rawValue();
    _savedProvider = flightMap->mapProvider()->rawValue();
    _savedType = flightMap->mapType()->rawValue();

    // Both tests start from AMap, which is where the offset help is shown.
    flightMap->mapProvider()->setRawValue(QStringLiteral("AMap"));
    flightMap->mapType()->setRawValue(QStringLiteral("Road"));
}

void MapProviderSettingsUITest::cleanup()
{
    AppSettings* const appSettings = SettingsManager::instance()->appSettings();
    FlightMapSettings* const flightMap = SettingsManager::instance()->flightMapSettings();

    appSettings->tiandituToken()->setRawValue(_savedToken);
    flightMap->mapProvider()->setRawValue(_savedProvider);
    flightMap->mapType()->setRawValue(_savedType);

    QmlUITestBase::cleanup();
}

void MapProviderSettingsUITest::_testSwitchButtonShownWithTokenAndSwitchesProvider()
{
    AppSettings* const appSettings = SettingsManager::instance()->appSettings();
    FlightMapSettings* const flightMap = SettingsManager::instance()->flightMapSettings();
    appSettings->tiandituToken()->setRawValue(QStringLiteral("unit-test-key"));

    startUI();
    if (QTest::currentTestFailed()) {
        return;
    }

    QVERIFY(openSettingsPage(QStringLiteral("Maps")));

    // With a key stored, the switch is offered and the "enter a key" prompt is not.
    QVERIFY(verifyVisibility(kSwitchButton, true, QStringLiteral("token stored")));
    QVERIFY(verifyVisibility(kEnterTokenButton, false, QStringLiteral("token stored")));

    QVERIFY(clickButton(kSwitchButton));

    QTRY_COMPARE_WITH_TIMEOUT(flightMap->mapProvider()->rawValue().toString(), QStringLiteral("TianDiTu"), TestTimeout::mediumMs());
    QTRY_COMPARE_WITH_TIMEOUT(flightMap->mapType()->rawValue().toString(), QStringLiteral("Satellite"), TestTimeout::mediumMs());
}

void MapProviderSettingsUITest::_testTokenHelpButtonShownWithoutTokenAndOpensTokens()
{
    AppSettings* const appSettings = SettingsManager::instance()->appSettings();
    appSettings->tiandituToken()->setRawValue(QString());

    startUI();
    if (QTest::currentTestFailed()) {
        return;
    }

    QVERIFY(openSettingsPage(QStringLiteral("Maps")));

    // Without a key the switch cannot work, so only the "enter a key" button shows.
    QVERIFY(verifyVisibility(kSwitchButton, false, QStringLiteral("no token")));
    QVERIFY(verifyVisibility(kEnterTokenButton, true, QStringLiteral("no token")));

    QVERIFY(clickButton(kEnterTokenButton));

    // The button filters the page to the Tokens section (the group index is passed as
    // sectionFilter). Its being no longer -1 proves the jump happened.
    QQuickItem* const page = findVisibleItem(_rootItem, QString::fromLatin1(kMapsPage));
    QVERIFY(page);
    QTRY_VERIFY_WITH_TIMEOUT(page->property("sectionFilter").toInt() >= 0, TestTimeout::mediumMs());
}
