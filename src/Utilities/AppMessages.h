#pragma once

#include <QtCore/QString>

// No-ops if called before qgcApp() exists.
namespace QGC {

/// Modal application message. Queued if the UI isn't ready yet.
/// rawMessage is the untranslated English message used only to look up troubleshooting
/// advice for display; it does not replace message.
void showAppMessage(const QString& message, const QString& title = QString(), const QString& rawMessage = QString());

/// Non-modal vehicle message. PreArm/preflight messages are suppressed
/// here; they're routed through the Vehicle path instead.
/// rawMessage is the untranslated English message used only to look up troubleshooting
/// advice for display; it does not replace message.
void showCriticalVehicleMessage(const QString& message, const QString& rawMessage = QString());

/// Modal reboot-required message. Debounced within 2 minutes.
void showRebootAppMessage(const QString& message, const QString& title = QString());

#ifdef QGC_UNITTEST_BUILD
/// true: the process was started to run unit tests, with or without a QGCApplication
bool runningUnitTests();

/// Called once, before anything asks
void setRunningUnitTests();
#else
constexpr bool runningUnitTests()
{
    return false;
}
#endif

}  // namespace QGC
