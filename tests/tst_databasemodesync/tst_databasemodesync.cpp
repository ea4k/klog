/***************************************************************************
                          tst_databasemodesync.cpp  -  description
                             -------------------
    begin                : dec 2026
    copyright            : (C) 2026 by Jaime Robles
    email                : jaime@robles.es
 ***************************************************************************/

/*****************************************************************************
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

// Regression tests for DataBase::updateTheModeTableAndSyncLog(), the function every DB
// update that adds modes runs to rebuild the mode table and remap the QSOs of the log.
//
// It used to update log.modeid while still reading "SELECT ... FROM log ORDER BY modeid".
// Since DB 0.031 log.modeid is indexed, so SQLite walked that index and every QSO whose
// modeid grew was read and remapped again, forever, corrupting the mode of the QSOs.
//
// These tests always work on a temporary DB file, never on the user's logbook.

#include <QtTest>
#include <QSqlQuery>
#include <QSqlError>
#include <QTemporaryDir>
#include "../../src/database/database.h"

class tst_DataBaseModeSync : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void init();
    void test_syncKeepsModesWhenIdsChange();
    void test_syncIgnoresLeftoverModeTemp();
    void test_syncSwappedIdsSameCallDateBand();
    void test_updateToLatestFrom031();
    void test_updateToLatestFrom032();
    void cleanupTestCase();

private:
    using QSOModes = QList<QPair<QString, QString>>;    // (mode, submode) of each QSO, by QSO id

    int modeRowId(const QString &submode);
    void insertQSOs(int count);
    QSOModes qsoModes();
    void reverseModeIds();
    bool exec(const QString &sq);

    QTemporaryDir tmpDir;
    DataBase *db = nullptr;
    // (mode, submode) pairs used for the QSOs: several modes, a mode without submodes and
    // the submodes added / fixed in #1160
    const QSOModes usedModes = {
        {"MFSK", "FT4"}, {"FT8", "FT8"}, {"SSB", "USB"}, {"SSB", "LSB"}, {"CW", "CW"},
        {"PSK", "PSK31"}, {"MFSK", "JTTY"}, {"MFSK", "MFSK128L"}, {"RTTY", "RTTY"},
        {"OFDM", "RIBBIT_SMS"}, {"DYNAMIC", "FREEDATA"}, {"HELL", "FSKH245"}
    };
    static constexpr int qsoCount = 1200;
};

bool tst_DataBaseModeSync::exec(const QString &sq)
{
    QSqlQuery query;
    if (query.exec(sq))
        return true;
    qWarning() << sq << query.lastError().text();
    return false;
}

void tst_DataBaseModeSync::initTestCase()
{
    QVERIFY(tmpDir.isValid());
    db = new DataBase(Q_FUNC_INFO, "99.9", tmpDir.filePath("logbook.dat"));
    QVERIFY(db->createConnection(Q_FUNC_INFO));
    QVERIFY(db->isTheDBCreated());
    // The bug only shows up with the index created by DB 0.031
    QSqlQuery query("SELECT COUNT(*) FROM sqlite_master WHERE type='index' AND name='idx_log_modeid'");
    QVERIFY(query.next());
    QCOMPARE(query.value(0).toInt(), 1);
}

void tst_DataBaseModeSync::init()
{
    QVERIFY(exec("DELETE FROM log"));
    QVERIFY(exec("DROP TABLE IF EXISTS modetemp"));
}

int tst_DataBaseModeSync::modeRowId(const QString &submode)
{
    QSqlQuery query;
    query.prepare("SELECT id FROM mode WHERE submode = :submode");
    query.bindValue(":submode", submode);
    if (!query.exec() || !query.next())
        return -1;
    return query.value(0).toInt();
}

void tst_DataBaseModeSync::insertQSOs(int count)
{
    QSqlQuery insert;
    QVERIFY(insert.prepare("INSERT INTO log (qso_date, call, bandid, modeid, submode, lognumber) "
                           "VALUES (:date, :call, 1, :modeid, :submode, 1)"));
    const QDateTime start(QDate(2026, 1, 1), QTime(0, 0), QTimeZone::utc());
    for (int i = 0; i < count; i++)
    {
        const auto &m = usedModes.at(i % usedModes.size());
        const int modeId = modeRowId(m.first);
        const int subModeId = modeRowId(m.second);
        QVERIFY2(modeId > 0 && subModeId > 0, qPrintable(m.first + "/" + m.second));
        insert.bindValue(":date", start.addSecs(60 * i).toString("yyyy-MM-dd hh:mm:ss"));
        insert.bindValue(":call", QString("EA%1TST").arg(i % 10));
        insert.bindValue(":modeid", modeId);
        insert.bindValue(":submode", subModeId);
        QVERIFY2(insert.exec(), qPrintable(insert.lastError().text()));
    }
}

tst_DataBaseModeSync::QSOModes tst_DataBaseModeSync::qsoModes()
{
    QSOModes result;
    QSqlQuery query("SELECT m.submode, s.submode FROM log "
                    "LEFT JOIN mode m ON m.id = log.modeid "
                    "LEFT JOIN mode s ON s.id = log.submode ORDER BY log.id");
    while (query.next())
        result.append({query.value(0).toString(), query.value(1).toString()});
    return result;
}

void tst_DataBaseModeSync::reverseModeIds()
{   // Reverses the ids of the mode table, and the ids stored in the log, so the QSOs keep
    // their modes but the new mode table built by the update has different ids: half of
    // the QSOs get a higher modeid and the other half a lower one.
    QSqlQuery query("SELECT MAX(id) FROM mode");
    QVERIFY(query.next());
    const int top = query.value(0).toInt() + 1;
    QVERIFY(exec("UPDATE mode SET id = -id"));
    QVERIFY(exec(QString("UPDATE mode SET id = %1 + id").arg(top)));
    QVERIFY(exec(QString("UPDATE log SET modeid = %1 - modeid, submode = %1 - submode").arg(top)));
}

void tst_DataBaseModeSync::test_syncKeepsModesWhenIdsChange()
{
    insertQSOs(qsoCount);
    const QSOModes before = qsoModes();
    QCOMPARE(before.size(), qsoCount);

    reverseModeIds();
    QCOMPARE(qsoModes(), before);   // Same modes, different ids

    QElapsedTimer timer;
    timer.start();
    QVERIFY(db->updateTheModeTableAndSyncLog());
    // It used to never finish; a generous limit so slow CI machines don't fail
    QVERIFY2(timer.elapsed() < 60000, qPrintable(QString("Took %1 ms").arg(timer.elapsed())));

    QCOMPARE(qsoModes(), before);   // Every QSO keeps its mode and submode
    QSqlQuery leftover("SELECT COUNT(*) FROM sqlite_master WHERE type='table' AND name='modetemp'");
    QVERIFY(leftover.next());
    QCOMPARE(leftover.value(0).toInt(), 0);     // modetemp was renamed to mode
}

void tst_DataBaseModeSync::test_syncIgnoresLeftoverModeTemp()
{   // An interrupted update (e.g. of an older KLog version) leaves modetemp behind, with
    // rows that are not valid anymore. They must not end up in the new mode table.
    insertQSOs(qsoCount / 4);
    const QSOModes before = qsoModes();

    QVERIFY(db->createTableMode(false));
    QVERIFY(exec("INSERT INTO modetemp (submode, name, cabrillo, deprecated) "
                 "VALUES ('MFSK128 MFSK128L', 'MFSK', 'DG', '0')"));    // Invalid, see #1160

    QVERIFY(db->updateTheModeTableAndSyncLog());
    QCOMPARE(qsoModes(), before);
    QCOMPARE(modeRowId("MFSK128 MFSK128L"), -1);
}

void tst_DataBaseModeSync::test_updateToLatestFrom031()
{   // The whole upgrade a user runs on start: from a 0.031 DB to the latest version
    insertQSOs(qsoCount / 4);
    const QSOModes before = qsoModes();

    QVERIFY(exec("DELETE FROM softwarecontrol"));
    QVERIFY(exec("INSERT INTO softwarecontrol (dateupgrade, softversion, dbversion) "
                 "VALUES ('2026-12-01', '2.6', '0.031')"));
    QCOMPARE(db->getDBVersion(), 0.031f);
    reverseModeIds();   // The new mode table will have different ids

    QVERIFY(db->updateToLatest());
    QCOMPARE(db->getDBVersion(), DBVersionf);
    QCOMPARE(qsoModes(), before);
}

void tst_DataBaseModeSync::test_updateToLatestFrom032()
{
    // DB 0.032 had just Alabama and Alaska, with IDs 1 and 2.
    QVERIFY(exec("UPDATE softwarecontrol SET dbversion = 0.032"));
    QVERIFY(exec("DELETE FROM arrl_sect_enumeration WHERE shortname NOT IN ('AL', 'AK')"));
    QVERIFY(exec("UPDATE arrl_sect_enumeration SET id = 2 WHERE shortname = 'AK'"));
    insertQSOs(1);
    QVERIFY(exec("UPDATE log SET arrl_sect = 'AK', my_arrl_sect = 'AL'"));

    QVERIFY(db->updateToLatest());
    QCOMPARE(db->getDBVersion(), DBVersionf);
    QSqlQuery sections("SELECT COUNT(*), COUNT(DISTINCT shortname) FROM arrl_sect_enumeration");
    QVERIFY(sections.next());
    QCOMPARE(sections.value(0).toInt(), 90);
    QCOMPARE(sections.value(1).toInt(), 90);
    QSqlQuery qso("SELECT a.id, b.id FROM log "
                  "JOIN arrl_sect_enumeration a ON a.shortname = log.arrl_sect "
                  "JOIN arrl_sect_enumeration b ON b.shortname = log.my_arrl_sect");
    QVERIFY(qso.next());
    QCOMPARE(qso.value(0).toInt(), 2);
    QCOMPARE(qso.value(1).toInt(), 1);
}

void tst_DataBaseModeSync::test_syncSwappedIdsSameCallDateBand()
{   // Two QSOs with the same call, date, band and log in different modes. log has a UNIQUE
    // constraint on (call, qso_date, bandid, modeid|submode, lognumber) and the rebuild swaps
    // the ids of both modes: updating the QSOs one by one, the first one gets the id the
    // second one still has, which used to fail with "UNIQUE constraint failed" (DB 0.029).
    const int cw = modeRowId("CW");
    const int ft8 = modeRowId("FT8");
    QVERIFY(cw > 0 && ft8 > 0);
    QVERIFY(exec(QString("UPDATE mode SET id = -1 WHERE id = %1").arg(cw)));
    QVERIFY(exec(QString("UPDATE mode SET id = %1 WHERE id = %2").arg(cw).arg(ft8)));
    QVERIFY(exec(QString("UPDATE mode SET id = %1 WHERE id = -1").arg(ft8)));

    QSqlQuery insert;
    QVERIFY(insert.prepare("INSERT INTO log (qso_date, call, bandid, modeid, submode, lognumber) "
                           "VALUES ('2026-12-05 10:00:00', 'EA4K', 1, :id, :id2, 1)"));
    for (const QString &mode : {QString("CW"), QString("FT8")})
    {
        insert.bindValue(":id", modeRowId(mode));
        insert.bindValue(":id2", modeRowId(mode));
        QVERIFY2(insert.exec(), qPrintable(insert.lastError().text()));
    }
    // And one QSO whose submode was never set (NULL)
    QVERIFY(exec(QString("INSERT INTO log (qso_date, call, bandid, modeid, submode, lognumber) "
                         "VALUES ('2026-12-05 11:00:00', 'EA4K', 1, %1, NULL, 1)").arg(modeRowId("CW"))));

    QVERIFY(db->updateTheModeTableAndSyncLog());

    const QSOModes after = qsoModes();
    QCOMPARE(after.size(), 3);
    QCOMPARE(after.at(0), qMakePair(QString("CW"), QString("CW")));
    QCOMPARE(after.at(1), qMakePair(QString("FT8"), QString("FT8")));
    // QSOs older than the submode column fall back to their mode (as updateTo029() does)
    QCOMPARE(after.at(2), qMakePair(QString("CW"), QString("CW")));
    QSqlQuery negatives("SELECT COUNT(*) FROM log WHERE modeid < 0 OR CAST(submode AS INTEGER) < 0");
    QVERIFY(negatives.next());
    QCOMPARE(negatives.value(0).toInt(), 0);
}

void tst_DataBaseModeSync::cleanupTestCase()
{
    delete db;
    db = nullptr;
}

QTEST_MAIN(tst_DataBaseModeSync)

#include "tst_databasemodesync.moc"
