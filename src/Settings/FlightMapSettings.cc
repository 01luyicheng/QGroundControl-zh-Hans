#include "FlightMapSettings.h"

#include <QtCore/QLocale>
#include <QtCore/QSettings>
#include <QtCore/QString>

#include "AppMessages.h"
#include "QGCLoggingCategory.h"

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
DECLARE_SETTINGSFACT(FlightMapSettings, elevationMapProvider)
