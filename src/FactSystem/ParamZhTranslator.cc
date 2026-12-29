#include "ParamZhTranslator.h"

#include <QGCLoggingCategory.h>
#include <QtCore/QFile>
#include <QtCore/QHash>
#include <QtCore/QJsonArray>
#include <QtCore/QJsonDocument>
#include <QtCore/QJsonObject>
#include <QtCore/QJsonValue>
#include <QtCore/QLocale>
#include <QtCore/QMutex>
#include <QtCore/QMutexLocker>
#include <QtCore/QStringList>

#include "FactMetaData.h"

QGC_LOGGING_CATEGORY(ParamZhTranslatorLog, "FactSystem.ParamZhTranslator")  // NOLINT(clazy-non-pod-global-static)

namespace {

struct ParamEntry
{
    QString shortDesc;
    QString longDesc;
    QStringList vehicles;  // empty: applies to every vehicle family
};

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
        if (entry.shortDesc.isEmpty() && entry.longDesc.isEmpty()) {
            continue;  // nothing this overlay could set
        }

        const QJsonArray vehicles = entryJson.value(QStringLiteral("vehicles")).toArray();
        for (const QJsonValueConstRef& vehicleValue : vehicles) {
            const QString vehicle = vehicleValue.toString();
            if (!vehicle.isEmpty()) {
                entry.vehicles.append(vehicle);
            }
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
    // Enums and bitmasks are deliberately left untouched.
    if (!entry->shortDesc.isEmpty()) {
        metaData->setShortDescription(entry->shortDesc);
    }
    if (!entry->longDesc.isEmpty()) {
        metaData->setLongDescription(entry->longDesc);
    }
}
