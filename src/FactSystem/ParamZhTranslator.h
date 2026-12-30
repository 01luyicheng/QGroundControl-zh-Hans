#pragma once

#include <QtCore/QLocale>

#include "QGCMAVLink.h"

class FactMetaData;

/// zh-Hans overlay for firmware parameter descriptions.
///
/// Display layer only: when the ui language is chinese, the short/long
/// descriptions from the built-in parameter dictionary are layered on top of
/// the firmware metadata. Enum/bitmask labels from the dictionary are installed
/// as display-only copies (FactMetaData::setDisplayEnumStrings /
/// setDisplayBitmaskStrings); the raw enum/bitmask strings are never touched,
/// since logic code (valueIndex, camera/flight mode mapping, ...) depends on
/// the original text. Parameter names are never touched - anything unmatched,
/// or when the ui language is not chinese, leaves the raw metadata unchanged.
/// Entries flagged "machine" in the dictionary are machine-translated drafts:
/// their zh-Hans long description gets an explicit review notice appended
/// (short descriptions and enum/bitmask labels are unchanged).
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
    /// entry. Enum/bitmask labels matching the metadata values are installed as
    /// display-only copies (entries without a translation keep the raw string).
    /// vehicleClass gates "vehicles"-scoped entries to their firmware family
    /// (an entry without a vehicles list applies to every vehicle class). Repeated
    /// calls on the same metadata are idempotent.
    static void apply(FactMetaData* metaData, QGCMAVLink::VehicleClass_t vehicleClass);

private:
    ParamZhTranslator() = delete;
};
