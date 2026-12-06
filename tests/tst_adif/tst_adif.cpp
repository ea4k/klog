/***************************************************************************
                          tst_Adif.h  -  description
                             -------------------
    begin                : Jan 2021
    copyright            : (C) 2021 by Jaime Robles
    email                : jaime@robles.es
 ***************************************************************************/

/****************************************************************************
 * This file is part of Testing suite of KLog.                               *
 *                                                                           *
 *    KLog is free software: you can redistribute it and/or modify           *
 *    it under the terms of the GNU General Public License as published by   *
 *    the Free Software Foundation, either version 3 of the License, or      *
 *    (at your option) any later version.                                    *
 *                                                                           *
 *    The testing suite of KLog is distributed in the hope that it will      *
 *    be useful, but WITHOUT ANY WARRANTY; without even the implied          *
 *    warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.       *
 *    See the GNU General Public License for more details.                   *
 *                                                                           *
 *    You should have received a copy of the GNU General Public License      *
 *    along with Testing suite of KLog.                                      *
 *    If not, see <https://www.gnu.org/licenses/>.                           *
 *                                                                           *
 *****************************************************************************/

#include <QtTest>
#include "../../src/adif.h"
#include "../../src/callsign.h"

class tst_Adif : public QObject
{
    Q_OBJECT

public:
    tst_Adif();
    ~tst_Adif();

private slots:
    void initTestCase(); //will be called before the first test function is executed.

    //void initTestCase_data(); // will be called to create a global test data table.
    void cleanupTestCase(); //will be called after the last test function was executed.
    void test_getADIFField();
    void test_Dates();
    void test_POTA();
    void test_WWFF();
    void test_setPair();
    void test_modes_data();
    void test_modes();
    void test_modeListMatchesADIF();
    void test_modeListConsistency();

private:
    Adif *adif;
};

tst_Adif::tst_Adif()
{
    adif = new Adif(Q_FUNC_INFO);
}

tst_Adif::~tst_Adif(){}

void tst_Adif::initTestCase()
{
    // qDebug("Called before everything else.");
}

void tst_Adif::cleanupTestCase()
{
    // qDebug("Called after last test.");
}

void tst_Adif::test_getADIFField()
{ // qString Utilities::getADIFField(const QString &_fieldName, const QString &_data)
   QVERIFY2(adif->getADIFField("CALL", "EA4K")=="<CALL:4>EA4K ", "Call");
   QVERIFY2(adif->getADIFField("CALLA", "EA4K")==QString(), "Non Valid");
   QVERIFY2(adif->isValidPower(10), "10 Not valid power");
  // qVERIFY2(!adif->isValidPower(10W), "10W Not valid power");
}

void tst_Adif::test_Dates()
{
    QVERIFY2(adif->getADIFDateStringFromLoTWDateTime("2025-08-01 20:15:10")=="20250801", "LoTW Date is wrong");

}

void tst_Adif::test_POTA()
{
    QVERIFY2(adif->isValidPOTA("ES-0150"), "ES-0150");
    QVERIFY2(adif->isValidPOTA("US-0001"), "US-0001");
    QVERIFY2(adif->isValidPOTA("US-2133"), "US-2133");
    QVERIFY2(adif->isValidPOTA("FR-13219"), "FR-13219");
    QVERIFY2(adif->isValidPOTA("gb-5662"), "gb-56629");
}

void tst_Adif::test_WWFF()
{
    QVERIFY2(adif->isValidPOTA("KFF-4655"), "KFF-4655");
    // qVERIFY2(adif->isValidPOTA("3DAFF-0002 "), "3DAFF-0002");
}

void tst_Adif::test_setPair()
{
    //qDebug() << Q_FUNC_INFO;
    /*
struct ADIFField {
    QString field;
    QString value;
    bool valid;
    // qChar type;
};
     */
    ADIFField pair;
    pair = adif->setPair("<QSO_DATE:8>20190528");
    QVERIFY2(pair.field == "QSO_DATE", "Pair-field-1");
    QVERIFY2(pair.value == "20190528", "Pair-value-1");
    QVERIFY2(pair.valid == true, "Pair-bool-1");

    pair = adif->setPair("<APP_LoTW_RXQSO:19>2019-05-28 21:23:13 // QSO record inserted/modified at LoTW");
    //qDebug() << Q_FUNC_INFO << " - " << pair.field;
    //qDebug() << Q_FUNC_INFO << " - " << pair.value;
    QVERIFY2(pair.field == "APP_LoTW_RXQSO", "Pair-field-2");
    QVERIFY2(pair.value == "2019-05-28 21:23:13", "Pair-value-2");
    QVERIFY2(pair.valid == true, "Pair-bool-2");

    // Regression test for issue #328: apostrophes in NAME and QTH must be
    // accepted and preserved exactly as-is (not stripped, not rejected).
    pair = adif->setPair("<NAME:7>O'Brien");
    QVERIFY2(pair.valid == true,          "Pair-apostrophe-name-valid");
    QVERIFY2(pair.field == "NAME",        "Pair-apostrophe-name-field");
    QVERIFY2(pair.value == "O'Brien",     "Pair-apostrophe-name-value");

    pair = adif->setPair("<QTH:13>Cap d'Antibes");
    QVERIFY2(pair.valid == true,              "Pair-apostrophe-qth-valid");
    QVERIFY2(pair.field == "QTH",             "Pair-apostrophe-qth-field");
    QVERIFY2(pair.value == "Cap d'Antibes",   "Pair-apostrophe-qth-value");

    // NAME field with uppercase header (as produced after the fixed import)
    pair = adif->setPair("<NAME:7>O'Brien");
    QVERIFY2(pair.valid == true,      "Pair-apostrophe-upper-valid");
    QVERIFY2(pair.value == "O'Brien", "Pair-apostrophe-upper-value");
}


// Mode / Submode enumeration of ADIF 3.1.8, transcribed from the specification:
// https://www.adif.org/318/ADIF_318.htm#Mode_Enumeration
// It is kept here, independently from Adif::setModes(), so the tests catch any
// mode or submode missing, misspelled or added by mistake in KLog.
// Import-only (deprecated) modes are not included as KLog must not export them.
// When a new ADIF version is released, update this table first.
static const QList<QPair<QString, QStringList>> &adifSpecModes()
{
    static const QList<QPair<QString, QStringList>> modes = {
        {"AM", {}},
        {"ARDOP", {}},
        {"ATV", {}},
        {"CHIP", {"CHIP64", "CHIP128"}},
        {"CLO", {}},
        {"CONTESTI", {}},
        {"CW", {"PCW"}},
        {"DIGITALVOICE", {"C4FM", "DMR", "DSTAR", "FREEDV", "M17"}},
        {"DOMINO", {"DOM-M", "DOM4", "DOM5", "DOM8", "DOM11", "DOM16", "DOM22", "DOM44", "DOM88",
                    "DOMINOEX", "DOMINOF"}},
        {"DYNAMIC", {"FREEDATA", "VARA HF", "VARA SATELLITE", "VARA FM 1200", "VARA FM 9600"}},
        {"FAX", {}},
        {"FM", {}},
        {"FSK441", {}},
        {"FSK", {"SCAMP_FAST", "SCAMP_SLOW", "SCAMP_VSLOW"}},
        {"FT8", {}},
        {"HELL", {"FMHELL", "FSKH105", "FSKH245", "FSKHELL", "HELL80", "HELLX5", "HELLX9", "HFSK",
                  "PSKHELL", "SLOWHELL"}},
        {"ISCAT", {"ISCAT-A", "ISCAT-B"}},
        {"JT4", {"JT4A", "JT4B", "JT4C", "JT4D", "JT4E", "JT4F", "JT4G"}},
        {"JT6M", {}},
        {"JT9", {"JT9-1", "JT9-2", "JT9-5", "JT9-10", "JT9-30", "JT9A", "JT9B", "JT9C", "JT9D", "JT9E",
                 "JT9E FAST", "JT9F", "JT9F FAST", "JT9G", "JT9G FAST", "JT9H", "JT9H FAST"}},
        {"JT44", {}},
        {"JT65", {"JT65A", "JT65B", "JT65B2", "JT65C", "JT65C2"}},
        // The spec lists "MFSK128 MFSK128L" without a comma: they are two submodes (klog#1160)
        {"MFSK", {"FSQCALL", "FST4", "FST4W", "FT2", "FT4", "JS8", "JTMS", "JTTY", "MFSK4", "MFSK8",
                  "MFSK11", "MFSK16", "MFSK22", "MFSK31", "MFSK32", "MFSK64", "MFSK64L", "MFSK128",
                  "MFSK128L", "Q65"}},
        {"MSK144", {}},
        {"MTONE", {"SCAMP_OO", "SCAMP_OO_SLW"}},
        {"MT63", {}},
        {"OFDM", {"RIBBIT_PIX", "RIBBIT_SMS"}},
        {"OLIVIA", {"OLIVIA 4/125", "OLIVIA 4/250", "OLIVIA 8/250", "OLIVIA 8/500", "OLIVIA 16/500",
                    "OLIVIA 16/1000", "OLIVIA 32/1000"}},
        {"OPERA", {"OPERA-BEACON", "OPERA-QSO"}},
        {"PAC", {"PAC2", "PAC3", "PAC4"}},
        {"PAX", {"PAX2"}},
        {"PKT", {}},
        {"PSK", {"8PSK125", "8PSK125F", "8PSK125FL", "8PSK250", "8PSK250F", "8PSK250FL", "8PSK500",
                 "8PSK500F", "8PSK1000", "8PSK1000F", "8PSK1200F", "FSK31", "PSK10", "PSK31", "PSK63",
                 "PSK63F", "PSK63RC4", "PSK63RC5", "PSK63RC10", "PSK63RC20", "PSK63RC32", "PSK125",
                 "PSK125C12", "PSK125R", "PSK125RC10", "PSK125RC12", "PSK125RC16", "PSK125RC4",
                 "PSK125RC5", "PSK250", "PSK250C6", "PSK250R", "PSK250RC2", "PSK250RC3", "PSK250RC5",
                 "PSK250RC6", "PSK250RC7", "PSK500", "PSK500C2", "PSK500C4", "PSK500R", "PSK500RC2",
                 "PSK500RC3", "PSK500RC4", "PSK800C2", "PSK800RC2", "PSK1000", "PSK1000C2", "PSK1000R",
                 "PSK1000RC2", "PSKAM10", "PSKAM31", "PSKAM50", "PSKFEC31", "QPSK31", "QPSK63",
                 "QPSK125", "QPSK250", "QPSK500", "SIM31"}},
        {"PSK2K", {}},
        {"Q15", {}},
        {"QRA64", {"QRA64A", "QRA64B", "QRA64C", "QRA64D", "QRA64E"}},
        {"ROS", {"ROS-EME", "ROS-HF", "ROS-MF"}},
        {"RTTY", {"ASCI"}},
        {"RTTYM", {}},
        {"SSB", {"LSB", "USB"}},
        {"SSTV", {}},
        {"T10", {}},
        {"THOR", {"THOR-M", "THOR4", "THOR5", "THOR8", "THOR11", "THOR16", "THOR22", "THOR25X4",
                  "THOR50X1", "THOR50X2", "THOR100"}},
        {"THRB", {"THRBX", "THRBX1", "THRBX2", "THRBX4", "THROB1", "THROB2", "THROB4"}},
        {"TOR", {"AMTORFEC", "GTOR", "NAVTEX", "SITORB"}},
        {"V4", {}},
        {"VOI", {}},
        {"WINMOR", {}},
        {"WSPR", {}}
    };
    return modes;
}

void tst_Adif::test_modes_data()
{
    QTest::addColumn<QString>("mode");
    QTest::addColumn<QStringList>("submodes");

    for (const auto &m : adifSpecModes())
        QTest::newRow(qPrintable(m.first)) << m.first << m.second;
}

void tst_Adif::test_modes()
{
    // Every ADIF mode and all of its submodes are supported, nothing more, nothing less
    QFETCH(QString, mode);
    QFETCH(QStringList, submodes);

    QVERIFY2(adif->isValidMode(mode), qPrintable("Missing mode: " + mode));
    // The parent mode is also accepted as submode and maps to itself
    QVERIFY2(adif->isValidSubMode(mode), qPrintable(mode));
    QCOMPARE(adif->getModeFromSubmode(mode), mode);

    for (const QString &sub : submodes)
    {
        QVERIFY2(adif->isValidSubMode(sub), qPrintable("Missing submode: " + mode + "/" + sub));
        QVERIFY2(!adif->isValidMode(sub), qPrintable("Submode defined as mode: " + sub));
        QCOMPARE(adif->getModeFromSubmode(sub), mode);
    }

    // No extra submodes in KLog for this mode
    for (const AdifMode &m : adif->getModeList())
    {
        if (m.mode != mode)
            continue;
        QStringList klogSubs = m.submodes;
        QStringList specSubs = submodes;
        klogSubs.sort();
        specSubs.sort();
        QCOMPARE(klogSubs, specSubs);
    }
}

void tst_Adif::test_modeListMatchesADIF()
{
    // KLog must not define any mode that is not in the ADIF spec
    QSet<QString> specModes;
    for (const auto &m : adifSpecModes())
        specModes.insert(m.first);

    for (const AdifMode &m : adif->getModeList())
        QVERIFY2(specModes.contains(m.mode), qPrintable("Mode not in ADIF: " + m.mode));

    QCOMPARE(adif->getModeList().size(), adifSpecModes().size());

    // Unknown values are rejected
    QVERIFY(!adif->isValidMode("NOTAMODE"));
    QVERIFY(!adif->isValidSubMode("NOTASUBMODE"));
    QVERIFY(adif->getModeFromSubmode("NOTASUBMODE").isEmpty());
}

void tst_Adif::test_modeListConsistency()
{
    // The old merged entry must not be accepted anymore (klog#1160)
    QVERIFY(!adif->isValidSubMode("MFSK128 MFSK128L"));

    // Every submode must belong to one single mode and must not be a mode itself,
    // otherwise getModeFromSubmode() would return an ambiguous result.
    QSet<QString> modes;
    for (const AdifMode &m : adif->getModeList())
    {
        QVERIFY2(!modes.contains(m.mode), qPrintable("Duplicated mode: " + m.mode));
        modes.insert(m.mode);
    }

    QSet<QString> submodes;
    for (const AdifMode &m : adif->getModeList())
    {
        for (const QString &sub : m.submodes)
        {
            QVERIFY2(!sub.trimmed().isEmpty(), qPrintable("Empty submode in " + m.mode));
            QVERIFY2(sub == sub.trimmed(), qPrintable("Submode with spaces around: " + sub));
            QVERIFY2(!submodes.contains(sub), qPrintable("Duplicated submode: " + sub));
            QVERIFY2(!modes.contains(sub), qPrintable("Submode also defined as mode: " + sub));
            submodes.insert(sub);
            QCOMPARE(adif->getModeFromSubmode(sub), m.mode);
        }
    }
}

QTEST_APPLESS_MAIN(tst_Adif)

#include "tst_adif.moc"
