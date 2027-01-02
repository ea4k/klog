/***************************************************************************
                          tst_databaseconnection.cpp  -  description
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

// Regression tests for DataBase::createConnection() (issue #1182).
//
// createDataBase() used to return false when the DB was properly created, so the SQLite
// settings were never applied. They must be applied each time the DB is opened, and they
// must be safe for the logbooks that are stored in a network folder (so, no WAL).
//
// These tests always work on a temporary DB file, never on the user's logbook.

#include <QtTest>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <memory>
#include "../../src/database/database.h"

class tst_DataBaseConnection : public QObject
{
    Q_OBJECT

private slots:
    void init();
    void cleanup();
    void test_newDB();
    void test_reopenedDB();
    void test_walDBGoesBackToDelete();

private:
    bool open();
    void close();
    QVariant value(const QString &sq);
    void checkSettings();

    std::unique_ptr<QTemporaryDir> tmpDir;
    std::unique_ptr<DataBase> db;
};

bool tst_DataBaseConnection::open()
{   // With version 0 the constructor does not open the DB, so the result of the first
    // createConnection(), the one that creates the DB, can be checked.
    db = std::make_unique<DataBase>(Q_FUNC_INFO, "0", tmpDir->filePath("logbook.dat"));
    return db->createConnection(Q_FUNC_INFO);
}

void tst_DataBaseConnection::close()
{
    db.reset();
    QSqlDatabase::removeDatabase(QSqlDatabase::defaultConnection);
}

QVariant tst_DataBaseConnection::value(const QString &sq)
{
    QSqlQuery query;
    if (!query.exec(sq) || !query.next())
        return QVariant();
    return query.value(0);
}

void tst_DataBaseConnection::checkSettings()
{
    QCOMPARE(value("PRAGMA journal_mode").toString(), QString("delete"));
    QCOMPARE(value("PRAGMA synchronous").toInt(), 2);       // FULL
    QCOMPARE(value("PRAGMA cache_size").toInt(), -20000);
    QCOMPARE(value("PRAGMA temp_store").toInt(), 2);        // MEMORY
}

void tst_DataBaseConnection::init()
{
    tmpDir = std::make_unique<QTemporaryDir>();
    QVERIFY(tmpDir->isValid());
}

void tst_DataBaseConnection::cleanup()
{
    close();
    tmpDir.reset();
}

void tst_DataBaseConnection::test_newDB()
{
    QVERIFY(open());
    QVERIFY(db->isTheDBCreated());
    QCOMPARE(db->getDBVersion(), DBVersionf);
    checkSettings();
}

void tst_DataBaseConnection::test_reopenedDB()
{
    QVERIFY(open());
    close();
    QVERIFY(open());
    checkSettings();
}

void tst_DataBaseConnection::test_walDBGoesBackToDelete()
{
    QVERIFY(open());
    QVERIFY(value("INSERT INTO log (qso_date, call, bandid, modeid, submode, lognumber) "
                  "VALUES ('2026-01-01 00:00:00', 'EA4K', 1, 1, 1, 1) RETURNING id").isValid());
    QCOMPARE(value("PRAGMA journal_mode=WAL").toString(), QString("wal"));
    close();

    QVERIFY(open());
    checkSettings();
    QCOMPARE(value("SELECT call FROM log").toString(), QString("EA4K"));
    QCOMPARE(value("SELECT COUNT(*) FROM log").toInt(), 1);
    QVERIFY(!QFile::exists(tmpDir->filePath("logbook.dat-wal")));
}

QTEST_MAIN(tst_DataBaseConnection)

#include "tst_databaseconnection.moc"
