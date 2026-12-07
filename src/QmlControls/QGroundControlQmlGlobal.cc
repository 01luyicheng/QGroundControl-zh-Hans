#include "QGroundControlQmlGlobal.h"

#include "ADSBVehicleManager.h"
#include "AppSettings.h"
#include "AudioOutput.h"
#include "FirmwarePluginManager.h"
#include "FlightMapSettings.h"
#include "GPSManager.h"
#include "LinkManager.h"
#include "LoggingCategoryModel.h"
#include "MAVLinkProtocol.h"
#include "MAVLinkSigningKeys.h"
#include "MissionCommandTree.h"
#include "MultiVehicleManager.h"
#include "PositionManager.h"
#include "QGCCorePlugin.h"
#include "QGCFormat.h"
#include "QGCMapEngineManager.h"
#include "QGCVersionCheck.h"
#include "SettingsManager.h"
#include "VideoManager.h"
#ifndef QGC_NO_SERIAL_LINK
#include "SerialPortManager.h"
#endif
#ifdef QT_DEBUG
#include "MockLink.h"
#endif

#include <QtCore/QLineF>
#include <QtCore/QLocale>
#include <QtCore/QSettings>
#include <QtGui/QClipboard>
#include <QtGui/QGuiApplication>

#include "qgc_version.h"

#include "QGCLoggingCategory.h"

QGC_LOGGING_CATEGORY(GuidedActionsControllerLog, "QMLControls.GuidedActionsController")

// First-run map position. Upstream starts at (0, 0) in the Gulf of Guinea, a blank patch
// of ocean for a new user. Default to mainland China at a country-wide zoom; the position
// is persisted from then on, so existing users keep their saved view. On first run we
// refine the view from the system locale territory so foreign-language users land on a
// map of their own region instead of China.
QGeoCoordinate QGroundControlQmlGlobal::_coord = QGeoCoordinate(35.0, 105.0);
double QGroundControlQmlGlobal::_zoom = 4;

namespace {

struct RegionView
{
    QLocale::Territory territory;
    double             latitude;
    double             longitude;
    double             zoom;
};

// Locale-driven starting views. Mainland-Chinese locales get the country-wide China view.
const RegionView kRegionViews[] = {
    { QLocale::China,          35.0,  105.0,  4.0 },
    { QLocale::Taiwan,         23.8,  120.9,  7.0 },
    { QLocale::HongKong,       22.4,  114.2,  9.0 },
    { QLocale::Macau,          22.2,  113.5,  10.0 },
    { QLocale::Singapore,      1.35,  103.8,  11.0 },
    { QLocale::UnitedStates,   39.5,  -98.8,  3.0 },
    { QLocale::Canada,         56.0,  -106.0, 3.0 },
    { QLocale::Mexico,         23.6,  -102.5, 4.0 },
    { QLocale::Brazil,         -10.0, -52.0,  3.0 },
    { QLocale::Argentina,      -34.0, -64.0,  4.0 },
    { QLocale::Chile,          -33.0, -71.0,  4.0 },
    { QLocale::Colombia,       4.0,   -73.0,  5.0 },
    { QLocale::UnitedKingdom,  54.0,  -2.0,   5.0 },
    { QLocale::Ireland,        53.4,  -8.0,   6.0 },
    { QLocale::France,         46.6,  2.2,    5.0 },
    { QLocale::Germany,        51.2,  10.4,   5.0 },
    { QLocale::Spain,          40.0,  -3.7,   5.0 },
    { QLocale::Portugal,       39.5,  -8.0,   6.0 },
    { QLocale::Italy,          42.8,  12.8,   5.0 },
    { QLocale::Netherlands,    52.2,  5.3,    7.0 },
    { QLocale::Belgium,        50.7,  4.5,    7.0 },
    { QLocale::Switzerland,    46.8,  8.2,    7.0 },
    { QLocale::Austria,        47.6,  14.1,   6.0 },
    { QLocale::Sweden,         62.0,  15.0,   4.0 },
    { QLocale::Norway,         61.0,  9.0,    4.0 },
    { QLocale::Finland,        64.0,  26.0,   4.0 },
    { QLocale::Poland,         52.0,  19.5,   5.0 },
    { QLocale::Ukraine,        49.0,  32.0,   4.0 },
    { QLocale::Russia,         61.0,  60.0,   2.0 },
    { QLocale::Turkey,         39.0,  35.0,   5.0 },
    { QLocale::Japan,          36.2,  138.3,  4.0 },
    { QLocale::SouthKorea,     36.5,  127.8,  6.0 },
    { QLocale::NorthKorea,     40.0,  127.0,  6.0 },
    { QLocale::India,          20.0,  78.0,   4.0 },
    { QLocale::Australia,      -25.0, 133.0,  4.0 },
    { QLocale::NewZealand,     -41.0, 173.0,  5.0 },
    { QLocale::Indonesia,      -2.0,  118.0,  4.0 },
    { QLocale::Thailand,       15.0,  101.0,  5.0 },
    { QLocale::Vietnam,        16.0,  107.0,  5.0 },
    { QLocale::Philippines,    12.0,  122.0,  5.0 },
    { QLocale::Malaysia,       4.0,   102.0,  5.0 },
    { QLocale::Egypt,          27.0,  30.0,   4.0 },
    { QLocale::SouthAfrica,    -29.0, 24.0,   4.0 },
    { QLocale::Nigeria,        9.0,   8.0,    5.0 },
};

} // namespace


QGroundControlQmlGlobal::QGroundControlQmlGlobal(QObject *parent)
    : QObject(parent)
    , _mapEngineManager(QGCMapEngineManager::instance())
    , _adsbVehicleManager(ADSBVehicleManager::instance())
    , _missionCommandTree(MissionCommandTree::instance())
    , _mavlinkSigningKeys(MAVLinkSigningKeys::instance())
    , _videoManager(VideoManager::instance())
    , _linkManager(LinkManager::instance())
    , _multiVehicleManager(MultiVehicleManager::instance())
    , _settingsManager(SettingsManager::instance())
    , _corePlugin(QGCCorePlugin::instance())
    , _globalPalette(new QGCPalette(this))
{
    // We clear the parent on this object since we run into shutdown problems caused by hybrid qml app. Instead we let it leak on shutdown.
    // setParent(nullptr);

    // Load last coordinates and zoom from config file
    QSettings settings;
    settings.beginGroup(_flightMapPositionSettingsGroup);
    const bool hadSavedPosition = settings.contains(_flightMapPositionLatitudeSettingsKey) &&
                                  settings.contains(_flightMapPositionLongitudeSettingsKey);
    if (!hadSavedPosition) {
        // First run: pick a starting view from the system locale so users see their own
        // region. Falls back to the China default above for any territory not listed.
        const QLocale::Territory territory = QLocale::system().territory();
        for (const RegionView& view : kRegionViews) {
            if (view.territory == territory) {
                _coord = QGeoCoordinate(view.latitude, view.longitude);
                _zoom = view.zoom;
                break;
            }
        }
    }
    _coord.setLatitude(settings.value(_flightMapPositionLatitudeSettingsKey,    _coord.latitude()).toDouble());
    _coord.setLongitude(settings.value(_flightMapPositionLongitudeSettingsKey,  _coord.longitude()).toDouble());
    _zoom = settings.value(_flightMapZoomSettingsKey, _zoom).toDouble();
    _flightMapPositionSettledTimer.setSingleShot(true);
    _flightMapPositionSettledTimer.setInterval(1000);
    (void) connect(&_flightMapPositionSettledTimer, &QTimer::timeout, this, []() {
        // When they settle, save flightMapPosition and Zoom to the config file
        QSettings settingsInner;
        settingsInner.beginGroup(_flightMapPositionSettingsGroup);
        settingsInner.setValue(_flightMapPositionLatitudeSettingsKey, _coord.latitude());
        settingsInner.setValue(_flightMapPositionLongitudeSettingsKey, _coord.longitude());
        settingsInner.setValue(_flightMapZoomSettingsKey, _zoom);
    });
    connect(this, &QGroundControlQmlGlobal::flightMapPositionChanged, this, [this](QGeoCoordinate){
        if (!_flightMapPositionSettledTimer.isActive()) {
            _flightMapPositionSettledTimer.start();
        }
    });
    connect(this, &QGroundControlQmlGlobal::flightMapZoomChanged, this, [this](double){
        if (!_flightMapPositionSettledTimer.isActive()) {
            _flightMapPositionSettledTimer.start();
        }
    });
    (void) connect(QGCVersionCheck::instance(), &QGCVersionCheck::newStableVersionChanged, this,
                   &QGroundControlQmlGlobal::newStableVersionChanged);
}

QGroundControlQmlGlobal::~QGroundControlQmlGlobal()
{
}

GPSManager* QGroundControlQmlGlobal::gpsManager() const
{
    return GPSManager::instance();
}

PositionManager* QGroundControlQmlGlobal::positionManager() const
{
    return GPSManager::instance()->positionManager();
}

void QGroundControlQmlGlobal::saveGlobalSetting (const QString& key, const QString& value)
{
    QSettings settings;
    settings.beginGroup(kQmlGlobalKeyName);
    settings.setValue(key, value);
}

QString QGroundControlQmlGlobal::loadGlobalSetting (const QString& key, const QString& defaultValue)
{
    QSettings settings;
    settings.beginGroup(kQmlGlobalKeyName);
    return settings.value(key, defaultValue).toString();
}

void QGroundControlQmlGlobal::saveBoolGlobalSetting (const QString& key, bool value)
{
    QSettings settings;
    settings.beginGroup(kQmlGlobalKeyName);
    settings.setValue(key, value);
}

bool QGroundControlQmlGlobal::loadBoolGlobalSetting (const QString& key, bool defaultValue)
{
    QSettings settings;
    settings.beginGroup(kQmlGlobalKeyName);
    return settings.value(key, defaultValue).toBool();
}

#ifdef QT_DEBUG
QGC_LOGGING_CATEGORY(QGroundControlQmlGlobalLog, "QMLControls.QGroundControlQmlGlobal")
#endif

void QGroundControlQmlGlobal::startMockLink(const QVariantMap& properties)
{
#ifdef QT_DEBUG
    MockConfiguration* const mockConfig = new MockConfiguration(QStringLiteral("MockLink"));
    for (auto it = properties.cbegin(); it != properties.cend(); ++it) {
        if (!mockConfig->setProperty(it.key().toUtf8().constData(), it.value())) {
            qCWarning(QGroundControlQmlGlobalLog) << "Invalid MockConfiguration property:" << it.key() << it.value();
        }
    }
    (void) MockLink::startMockLink(mockConfig);
#else
    Q_UNUSED(properties);
#endif
}

void QGroundControlQmlGlobal::stopOneMockLink(void)
{
#ifdef QT_DEBUG
    QList<SharedLinkInterfacePtr> sharedLinks = LinkManager::instance()->links();

    for (int i=0; i<sharedLinks.count(); i++) {
        LinkInterface* link = sharedLinks[i].get();
        MockLink* mockLink = qobject_cast<MockLink*>(link);
        if (mockLink) {
            mockLink->disconnect();
            return;
        }
    }
#endif
}

bool QGroundControlQmlGlobal::singleFirmwareSupport(void)
{
    return FirmwarePluginManager::instance()->singleFirmwareSupport();
}

bool QGroundControlQmlGlobal::singleVehicleSupport(void)
{
    return FirmwarePluginManager::instance()->singleVehicleSupport();
}

bool QGroundControlQmlGlobal::px4ProFirmwareSupported()
{
    return FirmwarePluginManager::instance()->firmwareClassSupported(QGCMAVLink::FirmwareClassPX4);
}

bool QGroundControlQmlGlobal::apmFirmwareSupported()
{
    return FirmwarePluginManager::instance()->firmwareClassSupported(QGCMAVLink::FirmwareClassArduPilot);
}

QString QGroundControlQmlGlobal::bigSizeToString(quint64 size)
{
    return QGC::bigSizeToString(size);
}

bool QGroundControlQmlGlobal::linesIntersect(QPointF line1A, QPointF line1B, QPointF line2A, QPointF line2B)
{
    QPointF intersectPoint;

    auto intersect = QLineF(line1A, line1B).intersects(QLineF(line2A, line2B), &intersectPoint);

    return  intersect == QLineF::BoundedIntersection &&
            intersectPoint != line1A && intersectPoint != line1B;
}

void QGroundControlQmlGlobal::setFlightMapPosition(QGeoCoordinate& coordinate)
{
    if (coordinate != flightMapPosition()) {
        _coord.setLatitude(coordinate.latitude());
        _coord.setLongitude(coordinate.longitude());
        emit flightMapPositionChanged(coordinate);
    }
}

void QGroundControlQmlGlobal::setFlightMapZoom(double zoom)
{
    if (zoom != flightMapZoom()) {
        _zoom = zoom;
        emit flightMapZoomChanged(zoom);
    }
}

QString QGroundControlQmlGlobal::qgcVersion(void)
{
    QString versionStr = QCoreApplication::applicationVersion();
    if(QSysInfo::buildAbi().contains("32"))
    {
        versionStr += QStringLiteral(" %1").arg(tr("32 bit"));
    }
    else if(QSysInfo::buildAbi().contains("64"))
    {
        versionStr += QStringLiteral(" %1").arg(tr("64 bit"));
    }
    return versionStr;
}

QString QGroundControlQmlGlobal::qgcAppDate()
{
    return QGC_APP_DATE;
}

QString QGroundControlQmlGlobal::newStableVersion()
{
    return QGCVersionCheck::instance()->newStableVersion();
}

QString QGroundControlQmlGlobal::altitudeFrameExtraUnits(AltitudeFrame altFrame)
{
    switch (altFrame) {
    case AltitudeFrameNone:
        return QString();
    case AltitudeFrameRelative:
        return tr("Rel");
    case AltitudeFrameAbsolute:
        return tr("AMSL");
    case AltitudeFrameCalcAboveTerrain:
        return tr("AGLC");
    case AltitudeFrameTerrain:
        return tr("AGL");
    case AltitudeFrameMixed:
        return tr("Mixed");
    }

    // Should never get here but makes some compilers happy
    return QString();
}

QString QGroundControlQmlGlobal::altitudeFrameShortDescription(AltitudeFrame altFrame)
{
    switch (altFrame) {
    case AltitudeFrameNone:
        return QString();
    case AltitudeFrameRelative:
        return tr("Relative (%1)").arg(altitudeFrameExtraUnits(altFrame));
    case AltitudeFrameAbsolute:
        return tr("Absolute (%1)").arg(altitudeFrameExtraUnits(altFrame));
    case AltitudeFrameCalcAboveTerrain:
        return tr("Above Terrain Calculated (%1)").arg(altitudeFrameExtraUnits(altFrame));
    case AltitudeFrameTerrain:
        return tr("Above Terrain (%1)").arg(altitudeFrameExtraUnits(altFrame));
    case AltitudeFrameMixed:
        return tr("Mixed");
    }

    // Should never get here but makes some compilers happy
    return QString();
}

void QGroundControlQmlGlobal::showMessageDialog(
    QObject* owner,
    const QString& title,
    const QString& text,
    int buttons,
    QJSValue acceptFunction,
    QJSValue closeFunction)
{
    emit showMessageDialogRequested(owner, title, text, buttons, acceptFunction, closeFunction);
}

void QGroundControlQmlGlobal::testAudioOutput()
{
    AudioOutput::instance()->testAudioOutput();
}

void QGroundControlQmlGlobal::copyToClipboard(const QString& text)
{
    QGuiApplication::clipboard()->setText(text);
}

QString QGroundControlQmlGlobal::elevationProviderName()
{
    return _settingsManager->flightMapSettings()->elevationMapProvider()->rawValue().toString();
}

QString QGroundControlQmlGlobal::elevationProviderNotice()
{
    return _settingsManager->flightMapSettings()->elevationMapProvider()->rawValue().toString();
}

QString QGroundControlQmlGlobal::parameterFileExtension() const
{
    return AppSettings::parameterFileExtension;
}

QString QGroundControlQmlGlobal::telemetryFileExtension() const
{
    return AppSettings::telemetryFileExtension;
}

QString QGroundControlQmlGlobal::appName()
{
    return QCoreApplication::applicationName();
}

QObject* QGroundControlQmlGlobal::serialPortManager() const
{
#ifndef QGC_NO_SERIAL_LINK
    auto* manager = SerialPortManager::instance();
    (void) manager->availablePorts();
    return manager;
#else
    return nullptr;
#endif
}
