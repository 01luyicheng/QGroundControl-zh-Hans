#include "ParamZhTranslator.h"

#include <QGCLoggingCategory.h>
#include <QtCore/QFile>
#include <QtCore/QHash>
#include <QtCore/QJsonArray>
#include <QtCore/QJsonDocument>
#include <QtCore/QJsonObject>
#include <QtCore/QJsonValue>
#include <QtCore/QLocale>
#include <QtCore/QMap>
#include <QtCore/QMutex>
#include <QtCore/QMutexLocker>
#include <QtCore/QStringList>
#include <QtMath>

#include "FactMetaData.h"

QGC_LOGGING_CATEGORY(ParamZhTranslatorLog, "FactSystem.ParamZhTranslator")  // NOLINT(clazy-non-pod-global-static)

namespace {

struct ParamEntry
{
    QString shortDesc;
    QString longDesc;
    QStringList vehicles;               // empty: applies to every vehicle family
    QMap<double, QString> values;       // enum numeric value -> zh label
    QMap<uint, QString> bitmaskLabels;  // bit index -> zh label
    bool machine = false;               // machine-translated draft: needs human review
    QString confidence;                 // "high" or "needs-review" (informational)
    QString note;                       // free-form dictionary note (informational)
};

// Appended to machine-translated long descriptions so users can tell drafts
// from reviewed entries. Kept short and uniform; the per-entry note is not
// repeated in the UI.
QString longDescriptionWithMachineNotice(const QString& longDesc, bool machine)
{
    if (!machine) {
        return longDesc;
    }
    return longDesc + QStringLiteral("\n\n（机翻初稿，待人工校对；仅供参考，请以固件官方文档为准）");
}

// Loaded lazily once; read-only afterwards. A load or parse failure keeps the
// table unusable so every lookup leaves the firmware metadata unchanged.
struct Dictionary
{
    QMutex mutex;
    bool loaded = false;
    bool valid = false;
    QHash<QString, ParamEntry> byName;    // canonical parameter name -> entry
    QHash<QString, QString> aliasToName;  // alias parameter name -> canonical parameter name
};

Dictionary* dictionary()
{
    static Dictionary dict;
    return &dict;
}

// Application ui locale, installed by QGCApplication::setLanguage().
QLocale& appLocale()
{
    static QLocale locale;  // default-constructed: follows the system locale until setLanguage() runs
    return locale;
}

// ArduPilot firmware family for a vehicle class. VTOL airframes run the Plane
// (fixed wing) firmware, so the Plane entries apply to them as well. An unknown
// vehicle class matches no family-scoped entry.
QString vehicleFamilyForClass(QGCMAVLink::VehicleClass_t vehicleClass)
{
    switch (vehicleClass) {
    case QGCMAVLink::VehicleClassMultiRotor:
        return QStringLiteral("Copter");
    case QGCMAVLink::VehicleClassFixedWing:
    case QGCMAVLink::VehicleClassVTOL:
        return QStringLiteral("Plane");
    default:
        return QString();
    }
}

// Enum value match against a dictionary key: qFuzzyCompare covers the relative
// error of decimal round-trips, the tiny absolute tolerance covers small keys.
bool valueMatches(double lhs, double rhs)
{
    return qFuzzyCompare(lhs + 1.0, rhs + 1.0) || (qAbs(lhs - rhs) < 1e-9);
}

// Two's-complement bit pattern of the value within its declared type width, so
// negative entries (e.g. an int8 -128) map to their high bit (bit 7).
quint64 bitmaskValuePattern(const QVariant& value, FactMetaData::ValueType_t type)
{
    switch (type) {
    case FactMetaData::valueTypeUint8:
    case FactMetaData::valueTypeInt8:
        return static_cast<quint8>(value.toUInt());
    case FactMetaData::valueTypeUint16:
    case FactMetaData::valueTypeInt16:
        return static_cast<quint16>(value.toUInt());
    case FactMetaData::valueTypeUint32:
    case FactMetaData::valueTypeInt32:
        return static_cast<quint32>(value.toLongLong());
    default:
        return static_cast<quint64>(value.toLongLong());
    }
}

void loadDictionary(Dictionary& dict, const QString& resourcePath)
{
    QFile file(resourcePath);
    if (!file.open(QIODevice::ReadOnly)) {
        qCWarning(ParamZhTranslatorLog) << "Failed to open parameter zh dictionary, table disabled:" << resourcePath;
        return;
    }

    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    if (!doc.isObject()) {
        qCWarning(ParamZhTranslatorLog) << "Invalid parameter zh dictionary, table disabled:" << resourcePath;
        return;
    }

    const QJsonObject entries = doc.object().value(QStringLiteral("entries")).toObject();
    if (entries.isEmpty()) {
        qCWarning(ParamZhTranslatorLog) << "Parameter zh dictionary has no entries, table disabled:" << resourcePath;
        return;
    }

    for (auto it = entries.constBegin(); it != entries.constEnd(); ++it) {
        const QJsonObject entryJson = it.value().toObject();

        ParamEntry entry;
        entry.shortDesc = entryJson.value(QStringLiteral("shortDesc")).toString();
        entry.longDesc = entryJson.value(QStringLiteral("longDesc")).toString();
        entry.machine = entryJson.value(QStringLiteral("machine")).toBool(false);
        entry.confidence = entryJson.value(QStringLiteral("confidence")).toString();
        entry.note = entryJson.value(QStringLiteral("note")).toString();

        const QJsonArray vehicles = entryJson.value(QStringLiteral("vehicles")).toArray();
        for (const QJsonValueConstRef& vehicleValue : vehicles) {
            const QString vehicle = vehicleValue.toString();
            if (!vehicle.isEmpty()) {
                entry.vehicles.append(vehicle);
            }
        }

        // Enum labels: JSON keys are numeric strings of the firmware enum values
        const QJsonObject values = entryJson.value(QStringLiteral("values")).toObject();
        for (auto vit = values.constBegin(); vit != values.constEnd(); ++vit) {
            bool ok = false;
            const double numericKey = vit.key().toDouble(&ok);
            const QString label = vit.value().toString();
            if (ok && !label.isEmpty()) {
                entry.values.insert(numericKey, label);
            }
        }

        // Bitmask labels: JSON keys are bit indices (bit n = value 1 << n)
        const QJsonObject bitmask = entryJson.value(QStringLiteral("bitmask")).toObject();
        for (auto bit = bitmask.constBegin(); bit != bitmask.constEnd(); ++bit) {
            bool ok = false;
            const uint bitIndex = bit.key().toUInt(&ok);
            const QString label = bit.value().toString();
            if (ok && !label.isEmpty()) {
                entry.bitmaskLabels.insert(bitIndex, label);
            }
        }

        if (entry.shortDesc.isEmpty() && entry.longDesc.isEmpty() && entry.values.isEmpty() && entry.bitmaskLabels.isEmpty()) {
            continue;  // nothing this overlay could set
        }

        dict.byName.insert(it.key(), entry);

        const QJsonArray aliases = entryJson.value(QStringLiteral("aliases")).toArray();
        for (const QJsonValueConstRef& aliasValue : aliases) {
            const QString alias = aliasValue.toString();
            // first entry wins; the dictionary must not carry conflicting aliases
            if (!alias.isEmpty() && !dict.aliasToName.contains(alias)) {
                dict.aliasToName.insert(alias, it.key());
            }
        }
    }

    dict.valid = true;
    qCDebug(ParamZhTranslatorLog) << "Parameter zh dictionary loaded:" << dict.byName.count() << "entries," << dict.aliasToName.count() << "aliases";
}

const Dictionary* ensureLoaded()
{
    Dictionary* const dict = dictionary();
    const QMutexLocker locker(&dict->mutex);
    if (!dict->loaded) {
        loadDictionary(*dict, QStringLiteral(":/FactSystem/paramstrings_zhHans.json"));
        dict->loaded = true;
    }
    return dict;
}

const ParamEntry* lookup(const Dictionary& dict, const QString& name, QGCMAVLink::VehicleClass_t vehicleClass)
{
    if (name.isEmpty()) {
        return nullptr;
    }

    const ParamEntry* entry = nullptr;

    const auto direct = dict.byName.constFind(name);
    if (direct != dict.byName.constEnd()) {
        entry = &direct.value();
    } else {
        const auto alias = dict.aliasToName.constFind(name);
        if (alias != dict.aliasToName.constEnd()) {
            const auto canonical = dict.byName.constFind(alias.value());
            if (canonical != dict.byName.constEnd()) {
                entry = &canonical.value();
            }
        }
    }

    if (!entry) {
        return nullptr;
    }

    // Vehicle gate: an entry listing families applies only to those families;
    // an unknown vehicle class never matches a family-scoped entry.
    if (!entry->vehicles.isEmpty()) {
        const QString family = vehicleFamilyForClass(vehicleClass);
        if (family.isEmpty() || !entry->vehicles.contains(family)) {
            return nullptr;
        }
    }

    return entry;
}

// Installs zh-Hans enum labels as a display-only copy. The raw enum strings are
// never modified: logic code (valueIndex, flight mode mapping, ...) depends on
// them. A value without a dictionary match keeps the raw string; when nothing
// matches at all the display list is left unset. Recomputing from the unchanged
// raw strings keeps repeated apply() calls idempotent.
void applyEnumLabels(FactMetaData& metaData, const ParamEntry& entry)
{
    const QVariantList enumValues = metaData.enumValues();
    const QStringList enumStrings = metaData.enumStrings();
    if (entry.values.isEmpty() || enumValues.isEmpty() || (enumValues.count() != enumStrings.count())) {
        return;
    }

    QStringList display;
    display.reserve(enumStrings.count());
    int hitCount = 0;
    for (int i = 0; i < enumValues.count(); ++i) {
        bool ok = false;
        const double numericValue = enumValues[i].toDouble(&ok);
        QString label;
        if (ok) {
            for (auto vit = entry.values.constBegin(); vit != entry.values.constEnd(); ++vit) {
                if (valueMatches(vit.key(), numericValue)) {
                    label = vit.value();
                    ++hitCount;
                    break;
                }
            }
        }
        // Unmatched slots keep the raw string
        display.append(label.isEmpty() ? enumStrings[i] : label);
    }

    // At least one hit to bother installing the display list
    if (hitCount > 0) {
        metaData.setDisplayEnumStrings(display);
    }
}

// Installs zh-Hans bitmask labels as a display-only copy, same contract as
// applyEnumLabels. bitmaskValues hold the actual bit values (1 << bitIndex);
// negative entries are handled via their unsigned bit pattern within the type.
void applyBitmaskLabels(FactMetaData& metaData, const ParamEntry& entry)
{
    const QVariantList bitmaskValues = metaData.bitmaskValues();
    const QStringList bitmaskStrings = metaData.bitmaskStrings();
    if (entry.bitmaskLabels.isEmpty() || bitmaskValues.isEmpty() || (bitmaskValues.count() != bitmaskStrings.count())) {
        return;
    }

    QStringList display;
    display.reserve(bitmaskStrings.count());
    int hitCount = 0;
    for (int i = 0; i < bitmaskValues.count(); ++i) {
        const quint64 pattern = bitmaskValuePattern(bitmaskValues[i], metaData.type());
        // Only single-bit values map to a bit index; multi-bit or zero keeps the raw string
        int bitIndex = -1;
        if ((pattern != 0) && ((pattern & (pattern - 1)) == 0)) {
            bitIndex = qCountTrailingZeroBits(pattern);
        }
        QString label;
        if (bitIndex >= 0) {
            const auto it = entry.bitmaskLabels.constFind(static_cast<uint>(bitIndex));
            if (it != entry.bitmaskLabels.constEnd()) {
                label = it.value();
                ++hitCount;
            }
        }
        display.append(label.isEmpty() ? bitmaskStrings[i] : label);
    }

    if (hitCount > 0) {
        metaData.setDisplayBitmaskStrings(display);
    }
}

}  // namespace

void ParamZhTranslator::setLocale(const QLocale& locale)
{
    appLocale() = locale;
}

void ParamZhTranslator::apply(FactMetaData* metaData, QGCMAVLink::VehicleClass_t vehicleClass)
{
    if (!metaData) {
        return;
    }

    // Only apply when the ui language is chinese. The locale is installed
    // explicitly by QGCApplication::setLanguage(); a default-constructed
    // QLocale is not sufficient because setLanguage() skips QLocale::setDefault()
    // for en_US, which would leave the gate on the system language.
    if (appLocale().language() != QLocale::Chinese) {
        return;
    }

    const Dictionary* const dict = ensureLoaded();
    if (!dict->valid) {
        return;
    }

    const ParamEntry* const entry = lookup(*dict, metaData->name(), vehicleClass);
    if (!entry) {
        return;
    }

    // Setting the same strings again keeps repeated apply() calls idempotent.
    // Enum/bitmask labels go to display-only copies; the raw strings stay untouched.
    if (!entry->shortDesc.isEmpty()) {
        metaData->setShortDescription(entry->shortDesc);
    }
    if (!entry->longDesc.isEmpty()) {
        // Machine-translated drafts carry an explicit review notice. Rebuilding from the
        // dictionary entry (not the current metadata text) keeps repeated apply() idempotent.
        metaData->setLongDescription(longDescriptionWithMachineNotice(entry->longDesc, entry->machine));
    }

    applyEnumLabels(*metaData, *entry);
    applyBitmaskLabels(*metaData, *entry);
}
