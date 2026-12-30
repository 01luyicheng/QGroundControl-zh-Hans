#include "ErrorAdviceTranslatorTest.h"

#include <QtCore/QLocale>
#include <QtCore/QStringList>
#include <QtCore/QVariantMap>

#include "ErrorAdviceTranslator.h"

// Advice lookups only apply below the locale gate, so every test runs with an
// explicitly installed chinese locale; cleanup restores the default (system
// following) locale the app installs before setLanguage() runs.
void ErrorAdviceTranslatorTest::init()
{
    ErrorAdviceTranslator::setLocale(QLocale(QLocale::Chinese, QLocale::China));
}

void ErrorAdviceTranslatorTest::cleanup()
{
    ErrorAdviceTranslator::setLocale(QLocale());
}

void ErrorAdviceTranslatorTest::_testLocaleGate()
{
    ErrorAdviceTranslator::setLocale(QLocale(QLocale::English, QLocale::UnitedStates));
    QVERIFY(!ErrorAdviceTranslator::hasAdvice(QStringLiteral("PreArm: Compass not calibrated")));
    QVERIFY(ErrorAdviceTranslator::adviceFor(QStringLiteral("PreArm: Compass not calibrated")).isEmpty());
    QVERIFY(!ErrorAdviceTranslator::hasAdvice(QStringLiteral("Comms Lost")));
    QVERIFY(ErrorAdviceTranslator::adviceFor(QString()).isEmpty());
}

void ErrorAdviceTranslatorTest::_testExactMatches()
{
    QVERIFY(ErrorAdviceTranslator::hasAdvice(QStringLiteral("PreArm: Baro: not healthy")));
    QVariantMap advice = ErrorAdviceTranslator::adviceFor(QStringLiteral("PreArm: Baro: not healthy"));
    QCOMPARE(advice.value(QStringLiteral("id")).toString(), QStringLiteral("prearm_baro_not_healthy"));
    QCOMPARE(advice.value(QStringLiteral("title")).toString(), QStringLiteral("气压计不健康"));

    advice = ErrorAdviceTranslator::adviceFor(QStringLiteral("PreArm: Compass not calibrated"));
    QCOMPARE(advice.value(QStringLiteral("id")).toString(), QStringLiteral("prearm_compass_not_calibrated"));
    QCOMPARE(advice.value(QStringLiteral("title")).toString(), QStringLiteral("罗盘未校准"));

    advice = ErrorAdviceTranslator::adviceFor(QStringLiteral("PreArm: No SD card"));
    QCOMPARE(advice.value(QStringLiteral("id")).toString(), QStringLiteral("prearm_no_sd_card"));

    advice = ErrorAdviceTranslator::adviceFor(QStringLiteral("Arming denied! Home position invalid"));
    QCOMPARE(advice.value(QStringLiteral("id")).toString(), QStringLiteral("px4_arming_denied_home"));
}

void ErrorAdviceTranslatorTest::_testRegexMatches()
{
    // capture groups: Compass <n> not found
    QVariantMap advice = ErrorAdviceTranslator::adviceFor(QStringLiteral("PreArm: Compass 2 not found"));
    QCOMPARE(advice.value(QStringLiteral("id")).toString(), QStringLiteral("prearm_compass_not_found"));

    // capture groups and whitespace quantifier
    advice = ErrorAdviceTranslator::adviceFor(QStringLiteral("PreArm: Check mag field:  123, max 456, min 78"));
    QCOMPARE(advice.value(QStringLiteral("id")).toString(), QStringLiteral("prearm_magfield"));

    // alternation and multiple capture groups
    advice = ErrorAdviceTranslator::adviceFor(QStringLiteral("PreArm: Roll (RC2) is not neutral"));
    QCOMPARE(advice.value(QStringLiteral("id")).toString(), QStringLiteral("prearm_rc_not_neutral"));

    advice = ErrorAdviceTranslator::adviceFor(QStringLiteral("PreArm: ALT_HOLD mode not armable"));
    QCOMPARE(advice.value(QStringLiteral("id")).toString(), QStringLiteral("prearm_mode_not_armable"));

    advice = ErrorAdviceTranslator::adviceFor(QStringLiteral("Battery 1 is low 14.2V used 1200 mAh"));
    QCOMPARE(advice.value(QStringLiteral("id")).toString(), QStringLiteral("batt_low"));

    advice = ErrorAdviceTranslator::adviceFor(QStringLiteral("Preflight Fail: Compass 1 uncalibrated"));
    QCOMPARE(advice.value(QStringLiteral("id")).toString(), QStringLiteral("px4_pf_mag_uncalibrated"));

    advice = ErrorAdviceTranslator::adviceFor(QStringLiteral("Parameter read failed: param: RC1_MIN (1,1) - timeout"));
    QCOMPARE(advice.value(QStringLiteral("id")).toString(), QStringLiteral("qgc_param_read_failed"));
}

void ErrorAdviceTranslatorTest::_testUnmatchedPassesThrough()
{
    const QStringList unmatched = {
        QStringLiteral("Some unknown message"),
        QStringLiteral("PreArm: Compass not calibrated "),  // trailing space: anchored regex must not match
        QStringLiteral("PreArm: Compass not calibrated_extra"),
        QStringLiteral("Comms Lost later"),
        QString(),
    };

    for (const QString& raw : unmatched) {
        QVERIFY(!ErrorAdviceTranslator::hasAdvice(raw));
        QVERIFY(ErrorAdviceTranslator::adviceFor(raw).isEmpty());
    }
}

void ErrorAdviceTranslatorTest::_testCorpusLoaded()
{
    // The embedded zh-Hans advice corpus must load and keep all 80 entries.
    QVERIFY2(ErrorAdviceTranslator::entryCount() >= 80, qPrintable(QStringLiteral("entryCount=%1").arg(ErrorAdviceTranslator::entryCount())));
}

void ErrorAdviceTranslatorTest::_testAdviceFields()
{
    const QVariantMap advice = ErrorAdviceTranslator::adviceFor(QStringLiteral("PreArm: Compass not calibrated"));
    QVERIFY(!advice.isEmpty());
    QCOMPARE(advice.value(QStringLiteral("severity")).toString(), QStringLiteral("critical"));
    QCOMPARE(advice.value(QStringLiteral("category")).toString(), QStringLiteral("compass"));
    QVERIFY(!advice.value(QStringLiteral("why")).toString().isEmpty());

    const QStringList steps = advice.value(QStringLiteral("steps")).toStringList();
    QVERIFY(steps.size() >= 3);

    const QStringList links = advice.value(QStringLiteral("links")).toStringList();
    QVERIFY(!links.isEmpty());

    const QStringList relatedParams = advice.value(QStringLiteral("relatedParams")).toStringList();
    QVERIFY(relatedParams.contains(QStringLiteral("COMPASS_ORIENT")));
}

void ErrorAdviceTranslatorTest::_testRawTextUnchanged()
{
    const QString raw = QStringLiteral("PreArm: Compass 1 not healthy");
    const QString original = raw;

    QVERIFY(ErrorAdviceTranslator::hasAdvice(raw));
    const QVariantMap advice = ErrorAdviceTranslator::adviceFor(raw);
    QCOMPARE(advice.value(QStringLiteral("id")).toString(), QStringLiteral("prearm_compass_not_healthy"));
    QCOMPARE(raw, original);

    // Repeated lookups are stable and still do not alter the input
    const QVariantMap second = ErrorAdviceTranslator::adviceFor(raw);
    QCOMPARE(second.value(QStringLiteral("id")).toString(), QStringLiteral("prearm_compass_not_healthy"));
    QCOMPARE(raw, original);
}

void ErrorAdviceTranslatorTest::_testArmingPrefixSwap()
{
    // AP_Arming uses Pre-Arm:/Arm: variants for the same check failure
    QVariantMap advice = ErrorAdviceTranslator::adviceFor(QStringLiteral("Pre-Arm: Compass not calibrated"));
    QCOMPARE(advice.value(QStringLiteral("id")).toString(), QStringLiteral("prearm_compass_not_calibrated"));

    advice = ErrorAdviceTranslator::adviceFor(QStringLiteral("Arm: No SD card"));
    QCOMPARE(advice.value(QStringLiteral("id")).toString(), QStringLiteral("prearm_no_sd_card"));
}

UT_REGISTER_TEST(ErrorAdviceTranslatorTest)
