#include "FlightMapSettings.h"

#include <QtCore/QLocale>
#include <QtCore/QSettings>
#include <QtCore/QString>

#include "AppMessages.h"
#include "AppSettings.h"
#include "QGCLoggingCategory.h"
#include "SettingsManager.h"

namespace {

// Bing is unreachable from mainland China, so a first run there would open on a blank
// map. Seed a reachable source only when the user has never stored a map preference,
// and only for mainland China; every other region keeps the upstream default.
void applyRegionDefaultMapSource()
{
    if (QGC::runningUnitTests()) {
        return;
    }

    QSettings settings;
    settings.beginGroup(FlightMapSettings::settingsGroup);
    if (settings.contains(FlightMapSettings::mapProviderName) || settings.contains(FlightMapSettings::mapTypeName)) {
        return;
    }

    if (QLocale::system().territory() != QLocale::China) {
        return;
    }

    // A stored TianDiTu key means the user already opted into that provider, and its tiles are
    // WGS-84 aligned, so prefer it over AMap's GCJ-02 offset. AppSettings is constructed before
    // FlightMapSettings in SettingsManager::init(); a reordered/null init just falls back to AMap.
    QString tiandituToken;
    if (SettingsManager* const settingsManager = SettingsManager::instance()) {
        if (AppSettings* const appSettings = settingsManager->appSettings()) {
            tiandituToken = appSettings->tiandituToken()->rawValue().toString().trimmed();
        }
    }

    if (!tiandituToken.isEmpty()) {
        settings.setValue(FlightMapSettings::mapProviderName, QStringLiteral("TianDiTu"));
        settings.setValue(FlightMapSettings::mapTypeName, QStringLiteral("Satellite"));
        return;
    }

    // AMap ships with this build and is reachable from mainland China without a token.
    settings.setValue(FlightMapSettings::mapProviderName, QStringLiteral("AMap"));
    settings.setValue(FlightMapSettings::mapTypeName, QStringLiteral("Road"));
}

}  // namespace

DECLARE_SETTINGGROUP(FlightMap, "FlightMap")
{
    applyRegionDefaultMapSource();
}

DECLARE_SETTINGSFACT(FlightMapSettings, mapProvider)
DECLARE_SETTINGSFACT(FlightMapSettings, mapType)
