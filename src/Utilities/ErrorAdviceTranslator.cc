#include "ErrorAdviceTranslator.h"

#include <QGCLoggingCategory.h>
#include <QtCore/QFile>
#include <QtCore/QHash>
#include <QtCore/QJsonArray>
#include <QtCore/QJsonDocument>
#include <QtCore/QJsonObject>
#include <QtCore/QJsonParseError>
#include <QtCore/QJsonValue>
#include <QtCore/QList>
#include <QtCore/QLocale>
#include <QtCore/QMutex>
#include <QtCore/QMutexLocker>
#include <QtCore/QPair>
#include <QtCore/QRegularExpression>
#include <QtCore/QStringList>
#include <QtCore/QVariantMap>

QGC_LOGGING_CATEGORY(ErrorAdviceTranslatorLog, "Utilities.ErrorAdviceTranslator")  // NOLINT(clazy-non-pod-global-static)

namespace {

const QString kAdviceResourcePath = QStringLiteral(":/ErrorAdvice/error-advice-zh.json");

struct AdviceEntry
{
    QString id;
    QString title;
    QString severity;
    QString category;
    QString why;
    QStringList steps;
    QStringList links;
    QStringList relatedParams;
    QString note;

    QVariantMap toVariantMap() const
    {
        QVariantMap map;
        map.insert(QStringLiteral("id"), id);
        map.insert(QStringLiteral("title"), title);
        map.insert(QStringLiteral("severity"), severity);
        map.insert(QStringLiteral("category"), category);
        map.insert(QStringLiteral("why"), why);
        map.insert(QStringLiteral("steps"), steps);
        map.insert(QStringLiteral("links"), links);
        map.insert(QStringLiteral("relatedParams"), relatedParams);
        if (!note.isEmpty()) {
            map.insert(QStringLiteral("note"), note);
        }
        return map;
    }
};

typedef QPair<QRegularExpression, int> RegexEntry_t;

// Loaded lazily once; the table is read-only afterwards. A corpus load failure
// disables advice lookups (fail-open) instead of affecting message handling.
struct AdviceTable
{
    QMutex mutex;
    bool loaded = false;
    bool valid = false;
    QList<AdviceEntry> entries;
    QHash<QString, int> exact;    // match value -> entry index
    QList<RegexEntry_t> regexes;  // corpus order -> entry index
};

AdviceTable* adviceTable()
{
    static AdviceTable table;
    return &table;
}

// Application ui locale, installed by QGCApplication::setLanguage().
QLocale& appLocale()
{
    static QLocale locale;  // default-constructed: follows the system locale until setLanguage() runs
    return locale;
}

QStringList stringListFromJson(const QJsonValue& value)
{
    QStringList result;
    const QJsonArray array = value.toArray();
    result.reserve(array.size());
    for (const QJsonValueConstRef& item : array) {
        const QString text = item.toString();
        if (!text.isEmpty()) {
            result.append(text);
        }
    }
    return result;
}

void loadTable(AdviceTable& table)
{
    QFile file(kAdviceResourcePath);
    if (!file.open(QIODevice::ReadOnly)) {
        qCWarning(ErrorAdviceTranslatorLog) << "Failed to open error advice corpus, advice disabled:" << kAdviceResourcePath;
        return;
    }

    QJsonParseError parseError{};
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &parseError);
    if ((parseError.error != QJsonParseError::NoError) || !doc.isObject()) {
        qCWarning(ErrorAdviceTranslatorLog) << "Invalid error advice corpus, advice disabled:" << kAdviceResourcePath << parseError.errorString();
        return;
    }

    const QJsonArray entries = doc.object().value(QStringLiteral("entries")).toArray();
    if (entries.isEmpty()) {
        qCWarning(ErrorAdviceTranslatorLog) << "Empty error advice corpus, advice disabled:" << kAdviceResourcePath;
        return;
    }

    for (const QJsonValueConstRef& entryValue : entries) {
        const QJsonObject entryObject = entryValue.toObject();
        const QJsonObject match = entryObject.value(QStringLiteral("match")).toObject();
        const QString id = entryObject.value(QStringLiteral("id")).toString();
        const QString type = match.value(QStringLiteral("type")).toString();
        const QString matchValue = match.value(QStringLiteral("value")).toString();
        const QString title = entryObject.value(QStringLiteral("title")).toString();
        const QString why = entryObject.value(QStringLiteral("why")).toString();
        if (id.isEmpty() || type.isEmpty() || matchValue.isEmpty() || title.isEmpty() || why.isEmpty()) {
            qCWarning(ErrorAdviceTranslatorLog) << "Skipping malformed error advice entry:" << id << matchValue;
            continue;
        }

        AdviceEntry entry;
        entry.id = id;
        entry.title = title;
        entry.severity = entryObject.value(QStringLiteral("severity")).toString();
        entry.category = entryObject.value(QStringLiteral("category")).toString();
        entry.why = why;
        entry.steps = stringListFromJson(entryObject.value(QStringLiteral("steps")));
        entry.links = stringListFromJson(entryObject.value(QStringLiteral("links")));
        entry.relatedParams = stringListFromJson(entryObject.value(QStringLiteral("relatedParams")));
        entry.note = entryObject.value(QStringLiteral("note")).toString();

        const int index = table.entries.size();
        if (type == QStringLiteral("exact")) {
            if (!table.exact.contains(matchValue)) {
                table.exact.insert(matchValue, index);
            }
        } else if (type == QStringLiteral("regex")) {
            const QRegularExpression regex(matchValue);
            if (!regex.isValid()) {
                qCWarning(ErrorAdviceTranslatorLog) << "Skipping invalid regex in error advice corpus:" << matchValue << regex.errorString();
                continue;
            }
            table.regexes.append({regex, index});
        } else {
            qCWarning(ErrorAdviceTranslatorLog) << "Skipping unknown match type in error advice corpus:" << id << type;
            continue;
        }

        table.entries.append(entry);
    }

    if (table.entries.isEmpty()) {
        qCWarning(ErrorAdviceTranslatorLog) << "No usable error advice entries, advice disabled:" << kAdviceResourcePath;
        return;
    }

    table.valid = true;
    qCDebug(ErrorAdviceTranslatorLog) << "Error advice table loaded:" << table.entries.count() << "entries," << table.exact.count() << "exact," << table.regexes.count() << "regex";
}

const AdviceTable* ensureLoaded()
{
    AdviceTable* const table = adviceTable();
    const QMutexLocker locker(&table->mutex);
    if (!table->loaded) {
        loadTable(*table);
        table->loaded = true;
    }
    return table;
}

// Exact matches first, then anchored regexes in corpus order.
const AdviceEntry* lookup(const AdviceTable& table, const QString& text)
{
    const auto it = table.exact.constFind(text);
    if (it != table.exact.cend()) {
        return &table.entries.at(it.value());
    }

    for (const RegexEntry_t& entry : table.regexes) {
        if (entry.first.match(text).hasMatch()) {
            return &table.entries.at(entry.second);
        }
    }

    return nullptr;
}

// AP_Arming sends the same check failure as "PreArm: X" / "Pre-Arm: X" / "Arm: X";
// the advice corpus only lists the "PreArm:" form, so other prefixes retry as-is.
const AdviceEntry* lookupWithArmingPrefixSwap(const AdviceTable& table, const QString& raw)
{
    const AdviceEntry* hit = lookup(table, raw);
    if (hit) {
        return hit;
    }

    static const QStringList kArmingPrefixes = {
        QStringLiteral("PreArm:"),
        QStringLiteral("Pre-Arm:"),
        QStringLiteral("Arm:"),
    };

    for (const QString& prefix : kArmingPrefixes) {
        if (!raw.startsWith(prefix)) {
            continue;
        }

        const QString body = raw.mid(prefix.length());
        for (const QString& other : kArmingPrefixes) {
            if (other == prefix) {
                continue;
            }

            hit = lookup(table, other + body);
            if (hit) {
                return hit;
            }
        }
    }

    return nullptr;
}

}  // namespace

void ErrorAdviceTranslator::setLocale(const QLocale& locale)
{
    appLocale() = locale;
}

bool ErrorAdviceTranslator::hasAdvice(const QString& raw)
{
    if (raw.isEmpty() || (appLocale().language() != QLocale::Chinese)) {
        return false;
    }

    const AdviceTable* const table = ensureLoaded();
    if (!table->valid) {
        return false;
    }

    return lookupWithArmingPrefixSwap(*table, raw) != nullptr;
}

QVariantMap ErrorAdviceTranslator::adviceFor(const QString& raw)
{
    if (raw.isEmpty() || (appLocale().language() != QLocale::Chinese)) {
        return {};
    }

    const AdviceTable* const table = ensureLoaded();
    if (!table->valid) {
        return {};
    }

    const AdviceEntry* const entry = lookupWithArmingPrefixSwap(*table, raw);
    return entry ? entry->toVariantMap() : QVariantMap();
}

int ErrorAdviceTranslator::entryCount()
{
    const AdviceTable* const table = ensureLoaded();
    return table->valid ? static_cast<int>(table->entries.count()) : 0;
}
