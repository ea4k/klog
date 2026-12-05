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


void tst_Adif::test_modes_data()
{
    QTest::addColumn<QString>("submode");
    QTest::addColumn<QString>("mode");

    // ADIF 3.1.5
    QTest::newRow("FSKH105")        << "FSKH105"        << "HELL";
    QTest::newRow("FSKH245")        << "FSKH245"        << "HELL";
    // ADIF 3.1.6
    QTest::newRow("SCAMP_FAST")     << "SCAMP_FAST"     << "FSK";
    QTest::newRow("SCAMP_SLOW")     << "SCAMP_SLOW"     << "FSK";
    QTest::newRow("SCAMP_VSLOW")    << "SCAMP_VSLOW"    << "FSK";
    QTest::newRow("SCAMP_OO")       << "SCAMP_OO"       << "MTONE";
    QTest::newRow("SCAMP_OO_SLW")   << "SCAMP_OO_SLW"   << "MTONE";
    // ADIF 3.1.7
    QTest::newRow("FT2")            << "FT2"            << "MFSK";
    QTest::newRow("FREEDATA")       << "FREEDATA"       << "DYNAMIC";
    QTest::newRow("RIBBIT_PIX")     << "RIBBIT_PIX"     << "OFDM";
    QTest::newRow("RIBBIT_SMS")     << "RIBBIT_SMS"     << "OFDM";
    // ADIF 3.1.8
    QTest::newRow("JTTY")           << "JTTY"           << "MFSK";
    // MFSK128 & MFSK128L are two different submodes (klog#1160)
    QTest::newRow("MFSK128")        << "MFSK128"        << "MFSK";
    QTest::newRow("MFSK128L")       << "MFSK128L"       << "MFSK";
}

void tst_Adif::test_modes()
{
    QFETCH(QString, submode);
    QFETCH(QString, mode);

    QVERIFY2(adif->isValidMode(mode), qPrintable(mode));
    QVERIFY2(adif->isValidSubMode(submode), qPrintable(submode));
    QCOMPARE(adif->getModeFromSubmode(submode), mode);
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
