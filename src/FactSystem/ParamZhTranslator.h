#pragma once

#include <QtCore/QLocale>

#include "QGCMAVLink.h"

class FactMetaData;

/// zh-Hans overlay for firmware parameter descriptions.
///
/// Display layer only: when the ui language is chinese, the short/long
/// descriptions from the built-in parameter dictionary are layered on top of
/// the firmware metadata. Parameter names, enums and bitmasks are never
/// touched - anything unmatched, or when the ui language is not chinese,
/// leaves the metadata unchanged, so parameters keep displaying and writing.
/// A dictionary load or parse failure disables the table entirely (fail-open).
class ParamZhTranslator
{
public:
    /// Installs the application ui locale. Called from QGCApplication::setLanguage().
    /// Checking this locale explicitly (instead of a default-constructed QLocale)
    /// is required because setLanguage() skips QLocale::setDefault() for en_US,
    /// which would otherwise leave the gate on the system language.
    static void setLocale(const QLocale& locale);

    /// Overlays the zh-Hans short/long description for metaData->name() onto the
    /// metadata, when the ui language is chinese and the dictionary has a matching
    /// entry. vehicleClass gates "vehicles"-scoped entries to their firmware family
    /// (an entry without a vehicles list applies to every vehicle class). Repeated
    /// calls on the same metadata are idempotent.
    static void apply(FactMetaData* metaData, QGCMAVLink::VehicleClass_t vehicleClass);

private:
    ParamZhTranslator() = delete;
};
