#include "ParamZhTranslatorTest.h"

#include <QtCore/QFile>
#include <QtCore/QJsonDocument>
#include <QtCore/QJsonObject>
#include <QtCore/QLocale>

#include "FactMetaData.h"
#include "ParamZhTranslator.h"

// The translator only applies below the locale gate, so every test runs with an
// explicitly installed chinese locale; cleanup restores the default (system
// following) locale the app installs before setLanguage() runs.
void ParamZhTranslatorTest::init()
{
    ParamZhTranslator::setLocale(QLocale(QLocale::Chinese, QLocale::China));
}

void ParamZhTranslatorTest::cleanup()
{
    ParamZhTranslator::setLocale(QLocale());
}

void ParamZhTranslatorTest::_testLocaleGate()
{
    // With an english ui locale the dictionary must never touch the metadata
    ParamZhTranslator::setLocale(QLocale(QLocale::English, QLocale::UnitedStates));
    FactMetaData metaData(FactMetaData::valueTypeString, QStringLiteral("FRAME_CLASS"), this);
    ParamZhTranslator::apply(&metaData, QGCMAVLink::VehicleClassMultiRotor);
    QCOMPARE(metaData.shortDescription(), QString());
    QCOMPARE(metaData.longDescription(), QString());

    // The default (unset, system following) locale is also gated off unless it is chinese
    ParamZhTranslator::setLocale(QLocale());
    ParamZhTranslator::apply(&metaData, QGCMAVLink::VehicleClassMultiRotor);
    QCOMPARE(metaData.shortDescription(), QString());
}

void ParamZhTranslatorTest::_testExactMatch()
{
    FactMetaData metaData(FactMetaData::valueTypeString, QStringLiteral("FRAME_CLASS"), this);
    ParamZhTranslator::apply(&metaData, QGCMAVLink::VehicleClassMultiRotor);
    QCOMPARE(metaData.shortDescription(), QStringLiteral("机架类型"));
    QVERIFY(!metaData.longDescription().isEmpty());
    QVERIFY(metaData.longDescription().contains(QStringLiteral("机架")));
}

void ParamZhTranslatorTest::_testAliasMatch()
{
    // RTL_ALT is a 4.6 alias of the RTL_ALT_M dictionary entry
    FactMetaData metaData(FactMetaData::valueTypeFloat, QStringLiteral("RTL_ALT"), this);
    ParamZhTranslator::apply(&metaData, QGCMAVLink::VehicleClassMultiRotor);
    QCOMPARE(metaData.shortDescription(), QStringLiteral("返航高度"));
    QVERIFY(!metaData.longDescription().isEmpty());
}

void ParamZhTranslatorTest::_testUnknownPassesThrough()
{
    FactMetaData metaData(FactMetaData::valueTypeString, QStringLiteral("SOME_UNKNOWN_PARAM_XYZ"), this);
    metaData.setShortDescription(QStringLiteral("English short"));
    metaData.setLongDescription(QStringLiteral("English long"));
    ParamZhTranslator::apply(&metaData, QGCMAVLink::VehicleClassMultiRotor);
    QCOMPARE(metaData.shortDescription(), QStringLiteral("English short"));
    QCOMPARE(metaData.longDescription(), QStringLiteral("English long"));
}

void ParamZhTranslatorTest::_testNullAndEmptyNameSafe()
{
    // Null metadata must not crash
    ParamZhTranslator::apply(nullptr, QGCMAVLink::VehicleClassMultiRotor);

    // An empty parameter name never matches
    FactMetaData metaData(FactMetaData::valueTypeString, QString(), this);
    ParamZhTranslator::apply(&metaData, QGCMAVLink::VehicleClassMultiRotor);
    QCOMPARE(metaData.shortDescription(), QString());
    QCOMPARE(metaData.longDescription(), QString());
}

void ParamZhTranslatorTest::_testVehicleFilter()
{
    // LOIT_SPEED_MS is scoped to Copter: applied for a multirotor, skipped for a fixed wing
    FactMetaData copterMetaData(FactMetaData::valueTypeFloat, QStringLiteral("LOIT_SPEED_MS"), this);
    ParamZhTranslator::apply(&copterMetaData, QGCMAVLink::VehicleClassMultiRotor);
    QCOMPARE(copterMetaData.shortDescription(), QStringLiteral("盘旋最大水平速度"));

    FactMetaData planeMetaData(FactMetaData::valueTypeFloat, QStringLiteral("LOIT_SPEED_MS"), this);
    ParamZhTranslator::apply(&planeMetaData, QGCMAVLink::VehicleClassFixedWing);
    QCOMPARE(planeMetaData.shortDescription(), QString());
    QCOMPARE(planeMetaData.longDescription(), QString());

    // BATT_MONITOR is shared by Copter and Plane: applied for both
    FactMetaData sharedCopterMetaData(FactMetaData::valueTypeInt32, QStringLiteral("BATT_MONITOR"), this);
    ParamZhTranslator::apply(&sharedCopterMetaData, QGCMAVLink::VehicleClassMultiRotor);
    QCOMPARE(sharedCopterMetaData.shortDescription(), QStringLiteral("电池监测类型"));

    FactMetaData sharedPlaneMetaData(FactMetaData::valueTypeInt32, QStringLiteral("BATT_MONITOR"), this);
    ParamZhTranslator::apply(&sharedPlaneMetaData, QGCMAVLink::VehicleClassFixedWing);
    QCOMPARE(sharedPlaneMetaData.shortDescription(), QStringLiteral("电池监测类型"));

    // An unknown vehicle class never matches a family-scoped entry
    FactMetaData genericMetaData(FactMetaData::valueTypeInt32, QStringLiteral("BATT_MONITOR"), this);
    ParamZhTranslator::apply(&genericMetaData, QGCMAVLink::VehicleClassGeneric);
    QCOMPARE(genericMetaData.shortDescription(), QString());
}

void ParamZhTranslatorTest::_testEnumAndBitmaskUntouched()
{
    // The dictionary overlay only touches the descriptions; enums and bitmasks
    // keep the firmware-provided strings (logic code depends on them)
    FactMetaData metaData(FactMetaData::valueTypeInt32, QStringLiteral("FRAME_CLASS"), this);
    const QStringList enumStrings = {QStringLiteral("Stabilize"), QStringLiteral("AltHold")};
    const QVariantList enumValues = {0, 2};
    metaData.setEnumInfo(enumStrings, enumValues);
    const QStringList bitmaskStrings = {QStringLiteral("FlagA"), QStringLiteral("FlagB")};
    const QVariantList bitmaskValues = {1, 2};
    metaData.setBitmaskInfo(bitmaskStrings, bitmaskValues);

    ParamZhTranslator::apply(&metaData, QGCMAVLink::VehicleClassMultiRotor);

    QCOMPARE(metaData.shortDescription(), QStringLiteral("机架类型"));
    QCOMPARE(metaData.enumStrings(), enumStrings);
    QCOMPARE(metaData.enumValues(), enumValues);
    QCOMPARE(metaData.bitmaskStrings(), bitmaskStrings);
    QCOMPARE(metaData.bitmaskValues(), bitmaskValues);
}

void ParamZhTranslatorTest::_testIdempotent()
{
    FactMetaData metaData(FactMetaData::valueTypeString, QStringLiteral("FRAME_CLASS"), this);
    ParamZhTranslator::apply(&metaData, QGCMAVLink::VehicleClassMultiRotor);
    const QString firstShort = metaData.shortDescription();
    const QString firstLong = metaData.longDescription();

    // Re-applying on the same metadata (e.g. a cached object) keeps the same strings
    ParamZhTranslator::apply(&metaData, QGCMAVLink::VehicleClassMultiRotor);
    QCOMPARE(metaData.shortDescription(), firstShort);
    QCOMPARE(metaData.longDescription(), firstLong);
}

void ParamZhTranslatorTest::_testDictionaryResource()
{
    // The embedded dictionary must be present and hold the full MVP set
    QFile file(QStringLiteral(":/FactSystem/paramstrings_zhHans.json"));
    QVERIFY(file.open(QIODevice::ReadOnly));
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    QVERIFY(doc.isObject());
    const QJsonObject entries = doc.object().value(QStringLiteral("entries")).toObject();
    QVERIFY2(entries.size() >= 400, "dictionary resource should contain at least 400 entries");
}

UT_REGISTER_TEST(ParamZhTranslatorTest, TestLabel::Unit)
