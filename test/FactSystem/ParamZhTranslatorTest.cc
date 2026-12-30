#include "ParamZhTranslatorTest.h"

#include <QtCore/QFile>
#include <QtCore/QJsonDocument>
#include <QtCore/QJsonObject>
#include <QtCore/QLocale>

#include "Fact.h"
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
    // The dictionary overlay only touches the descriptions (plus display-only
    // label copies); the raw enums and bitmasks keep the firmware-provided
    // strings (logic code depends on them)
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
    // Display copies get the zh labels for matched values (0 -> 未定义, 2 -> 六旋翼)
    QCOMPARE(metaData.displayEnumStrings(), (QStringList{QStringLiteral("未定义"), QStringLiteral("六旋翼")}));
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

void ParamZhTranslatorTest::_testEnumDisplayLabels()
{
    // FRAME_CLASS enum values 1/2/3 carry zh labels in the dictionary
    FactMetaData metaData(FactMetaData::valueTypeInt32, QStringLiteral("FRAME_CLASS"), this);
    const QStringList enumStrings = {QStringLiteral("Quadrotor"), QStringLiteral("Hexarotor"), QStringLiteral("OctaQuadrotor")};
    const QVariantList enumValues = {1, 2, 3};
    metaData.setEnumInfo(enumStrings, enumValues);

    ParamZhTranslator::apply(&metaData, QGCMAVLink::VehicleClassMultiRotor);

    QCOMPARE(metaData.displayEnumStrings(), (QStringList{QStringLiteral("四旋翼"), QStringLiteral("六旋翼"), QStringLiteral("八旋翼")}));
    // The raw lists stay untouched: logic code depends on the original strings
    QCOMPARE(metaData.enumStrings(), enumStrings);
    QCOMPARE(metaData.enumValues(), enumValues);
}

void ParamZhTranslatorTest::_testEnumPartialCoverage()
{
    // A value missing from the dictionary keeps the raw string; the others translate
    FactMetaData metaData(FactMetaData::valueTypeInt32, QStringLiteral("FRAME_CLASS"), this);
    const QStringList enumStrings = {QStringLiteral("Quadrotor"), QStringLiteral("Hexarotor"), QStringLiteral("Custom")};
    const QVariantList enumValues = {1, 2, 99};
    metaData.setEnumInfo(enumStrings, enumValues);

    ParamZhTranslator::apply(&metaData, QGCMAVLink::VehicleClassMultiRotor);

    QCOMPARE(metaData.displayEnumStrings(), (QStringList{QStringLiteral("四旋翼"), QStringLiteral("六旋翼"), QStringLiteral("Custom")}));
    QCOMPARE(metaData.enumStrings(), enumStrings);

    // No value matches at all: no display list is installed and the getter
    // falls back to the raw list
    FactMetaData noHitMetaData(FactMetaData::valueTypeInt32, QStringLiteral("FRAME_CLASS"), this);
    const QStringList noHitStrings = {QStringLiteral("Foo"), QStringLiteral("Bar")};
    noHitMetaData.setEnumInfo(noHitStrings, {88, 99});
    ParamZhTranslator::apply(&noHitMetaData, QGCMAVLink::VehicleClassMultiRotor);
    QCOMPARE(noHitMetaData.displayEnumStrings(), noHitStrings);
}

void ParamZhTranslatorTest::_testBitmaskDisplayLabels()
{
    // ARMING_SKIPCHK dictionary labels are keyed by bit index: bit 1 (value 2)
    // -> 气压计, bit 2 (value 4) -> 罗盘; bit 20 has no entry and keeps the raw string
    FactMetaData metaData(FactMetaData::valueTypeUint32, QStringLiteral("ARMING_SKIPCHK"), this);
    const QStringList bitmaskStrings = {QStringLiteral("Baro"), QStringLiteral("Compass"), QStringLiteral("Extra")};
    const QVariantList bitmaskValues = {2u, 4u, 1u << 20};
    metaData.setBitmaskInfo(bitmaskStrings, bitmaskValues);

    ParamZhTranslator::apply(&metaData, QGCMAVLink::VehicleClassMultiRotor);

    QCOMPARE(metaData.displayBitmaskStrings(), (QStringList{QStringLiteral("气压计"), QStringLiteral("罗盘"), QStringLiteral("Extra")}));
    QCOMPARE(metaData.bitmaskStrings(), bitmaskStrings);
    QCOMPARE(metaData.bitmaskValues(), bitmaskValues);
}

void ParamZhTranslatorTest::_testDisplayLocaleGate()
{
    // With an english ui locale the display lists are never installed
    ParamZhTranslator::setLocale(QLocale(QLocale::English, QLocale::UnitedStates));
    FactMetaData metaData(FactMetaData::valueTypeInt32, QStringLiteral("FRAME_CLASS"), this);
    const QStringList enumStrings = {QStringLiteral("Quadrotor"), QStringLiteral("Hexarotor")};
    metaData.setEnumInfo(enumStrings, {1, 2});
    const QStringList bitmaskStrings = {QStringLiteral("Baro"), QStringLiteral("Compass")};
    metaData.setBitmaskInfo(bitmaskStrings, {2u, 4u});

    ParamZhTranslator::apply(&metaData, QGCMAVLink::VehicleClassMultiRotor);

    QCOMPARE(metaData.displayEnumStrings(), enumStrings);
    QCOMPARE(metaData.displayBitmaskStrings(), bitmaskStrings);
    QVERIFY(metaData.shortDescription().isEmpty());
}

void ParamZhTranslatorTest::_testFactDisplayProperties()
{
    // The Fact-level getters feed QML: enumStringValue() and
    // selectedBitmaskStrings() pick up the zh-Hans labels
    Fact enumFact(0, QStringLiteral("FRAME_CLASS"), FactMetaData::valueTypeInt32, this);
    FactMetaData* const enumMetaData = enumFact.metaData();
    QVERIFY(enumMetaData);
    enumMetaData->setName(QStringLiteral("FRAME_CLASS"));
    enumMetaData->setEnumInfo({QStringLiteral("Quadrotor"), QStringLiteral("Hexarotor")}, {1, 2});
    ParamZhTranslator::apply(enumMetaData, QGCMAVLink::VehicleClassMultiRotor);

    enumFact.setRawValue(QVariant(1));
    QCOMPARE(enumFact.enumStringValue(), QStringLiteral("四旋翼"));
    QCOMPARE(enumFact.displayEnumStrings(), (QStringList{QStringLiteral("四旋翼"), QStringLiteral("六旋翼")}));
    // Writing back by raw enum string keeps working through the untouched raw list
    QCOMPARE(enumFact.valueIndex(QStringLiteral("Hexarotor")), 1);

    Fact bitmaskFact(0, QStringLiteral("ARMING_SKIPCHK"), FactMetaData::valueTypeUint32, this);
    FactMetaData* const bitmaskMetaData = bitmaskFact.metaData();
    QVERIFY(bitmaskMetaData);
    bitmaskMetaData->setName(QStringLiteral("ARMING_SKIPCHK"));
    bitmaskMetaData->setBitmaskInfo({QStringLiteral("Baro"), QStringLiteral("Compass"), QStringLiteral("Extra")}, {2u, 4u, 1u << 20});
    ParamZhTranslator::apply(bitmaskMetaData, QGCMAVLink::VehicleClassMultiRotor);

    bitmaskFact.setRawValue(QVariant(6u));
    QCOMPARE(bitmaskFact.selectedBitmaskStrings(), (QStringList{QStringLiteral("气压计"), QStringLiteral("罗盘")}));
    QCOMPARE(bitmaskFact.displayBitmaskStrings(), (QStringList{QStringLiteral("气压计"), QStringLiteral("罗盘"), QStringLiteral("Extra")}));
}

void ParamZhTranslatorTest::_testMachineTranslationMarker()
{
    // SERVO3_MIN is flagged machine=true in the dictionary: its long description
    // carries the explicit machine-translation notice
    FactMetaData machineMetaData(FactMetaData::valueTypeUint16, QStringLiteral("SERVO3_MIN"), this);
    ParamZhTranslator::apply(&machineMetaData, QGCMAVLink::VehicleClassMultiRotor);
    QVERIFY(!machineMetaData.longDescription().isEmpty());
    QVERIFY(machineMetaData.longDescription().contains(QStringLiteral("机翻初稿")));
    QVERIFY(machineMetaData.longDescription().contains(QStringLiteral("待人工校对")));

    // Re-applying does not duplicate the notice
    const QString firstLong = machineMetaData.longDescription();
    ParamZhTranslator::apply(&machineMetaData, QGCMAVLink::VehicleClassMultiRotor);
    QCOMPARE(machineMetaData.longDescription(), firstLong);

    // FRAME_CLASS is a reviewed (non-machine) entry: no notice
    FactMetaData reviewedMetaData(FactMetaData::valueTypeInt32, QStringLiteral("FRAME_CLASS"), this);
    ParamZhTranslator::apply(&reviewedMetaData, QGCMAVLink::VehicleClassMultiRotor);
    QVERIFY(!reviewedMetaData.longDescription().isEmpty());
    QVERIFY(!reviewedMetaData.longDescription().contains(QStringLiteral("机翻初稿")));
    QVERIFY(!reviewedMetaData.longDescription().contains(QStringLiteral("待人工校对")));
}

UT_REGISTER_TEST(ParamZhTranslatorTest)
