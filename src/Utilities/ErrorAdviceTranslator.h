#pragma once

#include <QtCore/QLocale>
#include <QtCore/QString>
#include <QtCore/QVariantMap>

/// Chinese troubleshooting advice for firmware/QGC error and warning messages.
///
/// Display layer only: the embedded advice corpus is matched against the raw
/// English message text and never modifies or replaces the original message.
/// Lookups are enabled only for a chinese ui locale; when the locale is not
/// chinese, the table is unavailable or nothing matches, an empty map is
/// returned and callers keep showing the message as before.
class ErrorAdviceTranslator
{
public:
    /// Installs the application ui locale. Called from QGCApplication::setLanguage().
    /// Checking this locale explicitly (instead of a default-constructed QLocale)
    /// is required because setLanguage() skips QLocale::setDefault() for en_US,
    /// which would otherwise leave the gate on the system language.
    static void setLocale(const QLocale& locale);

    /// True when an advice entry matches the raw English message text.
    static bool hasAdvice(const QString& raw);

    /// Returns the advice entry matching the raw English message text:
    /// { id, title, severity, category, why, steps, links, relatedParams, note? }
    /// Returns an empty map on any mismatch, corpus load failure or non-chinese locale.
    static QVariantMap adviceFor(const QString& raw);

    /// Number of loaded advice entries (0 when the corpus failed to load). Intended
    /// for diagnostics and tests.
    static int entryCount();

private:
    ErrorAdviceTranslator() = delete;
};
