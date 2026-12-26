/***************************************************************************
                          tst_mainwindow.h  -  description
                             -------------------
    begin                : Jan 2021
    copyright            : (C) 2021 by Jaime Robles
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

#include <QtTest>
#include <QtWidgets>
#include <QPrinter>
#include <QSqlQuery>
#include <QPrintDialog>
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QtAlgorithms>
#include <QDesktopServices>
#include <QUrl>

#include "../../src/aboutdialog.h"
#include "../../src/awarddxmarathon.h"
#include "../../src/awards.h"
#include "../../src/awardswidget.h"
#include "../../src/database/database.h"
#include "../../src/dataproxy_sqlite.h"
#include "../../src/downloadcty.h"
#include "../../src/dxccstatuswidget.h"
#include "../../src/dxcluster/dxcluster.h"
#include "../../src/dxcluster/dxclusterassistant.h"
#include "../../src/dxcluster/dxspot.h"
#include "../../src/elog/elogclublog.h"
#include "../../src/elog/elogqrzlog.h"
#include "../../src/elog/eqslutilities.h"
#include "../../src/elog/lotwutilities.h"
#include "../../src/fileawardmanager.h"
#include "../../src/filemanager.h"
#include "../../src/frequency.h"
#include "../../src/hamlibclass.h"
#include "../../src/infowidget.h"
#include "../../src/inputwidgets/mainwindowinputeqsl.h"
#include "../../src/inputwidgets/mainwindowinputothers.h"
#include "../../src/inputwidgets/mainwindowinputqsl.h"
#include "../../src/inputwidgets/mainwindowinputqso.h"
#include "../../src/inputwidgets/mainwindowmydatatab.h"
#include "../../src/inputwidgets/mainwindowsattab.h"
#include "../../src/klogdefinitions.h"
#include "../../src/locator.h"
#include "../../src/logmodel.h"
#include "../../src/logwindow.h"
#include "../../src/mainqsoentrywidget.h"
#include "../../src/mainwindow.h"
#include "../../src/qso.h"
#include "../../src/searchwidget.h"
#include "../../src/setupdialog.h"
#include "../../src/setuppages/setuppagemisc.h"
#include "../../src/setuppages/setuppageuserdata.h"
#include "../../src/showerrordialog.h"
#include "../../src/softwareupdate.h"
#include "../../src/statisticswidget.h"
#include "../../src/tipsdialog.h"
#include "../../src/udpserver.h"
#include "../../src/updatesatsdata.h"
#include "../../src/updatesettings.h"
#include "../../src/utilities.h"
#include "../../src/widgets/adiflotwexportwidget.h"
#include "../../src/widgets/map/locatorinfoprovider.h"
#include "../../src/widgets/map/mapwindowwidget.h"
#include "../../src/widgets/showadifimportwidget.h"
#include "../../src/widgets/showkloglogwidget.h"
#include "../../src/world.h"

// http://blog.davidecoppola.com/2018/01/gui-unit-testing-with-qt-test-introduction/
// http://blog.davidecoppola.com/2018/01/gui-unit-testing-with-qt-test-advanced/
class tst_MainWindow : public QObject
{
    Q_OBJECT

public:
    tst_MainWindow();
    ~tst_MainWindow();

private slots:
    void initTestCase();
    //void cleanupTestCase();
    void init();
    void test_Constructor();
    void test_focusOrder();
    void test_QSOEntry();
    void test_Settings();
    void test_UDPOnSatellite_data();
    void test_UDPOnSatellite();
    void test_UDPTerrestrial();
    void test_SetupKeepsSatellite();
    void test_UDPStationJustLogged();
    void test_UDPReportReceived();
    void test_UDPLateQSO();
    void test_AddOnSatellite_data();
    void test_AddOnSatellite();

private:
    MainWindow *mainWindow = nullptr;
    World *world = nullptr;
    // qWidget *testCandidate;

public slots:
    void slotTimeOut();
};

tst_MainWindow::tst_MainWindow()
{
    // Building MainWindow and opening Setup show modal dialogs: with no one to
    // close them the test would block.
    QTimer *dialogCloser = new QTimer(this);
    connect(dialogCloser, &QTimer::timeout, this, []() {
        if (QDialog *dialog = qobject_cast<QDialog *>(QApplication::activeModalWidget()))
            dialog->reject();
    });
    dialogCloser->start(200);
}

tst_MainWindow::~tst_MainWindow(){}

void tst_MainWindow::initTestCase()
{
    Utilities util(Q_FUNC_INFO);
    // This test adds QSOs. In Windows QDir::homePath() ignores USERPROFILE, so the
    // isolated HOME defined in tests/CMakeLists.txt does not protect the user's log.
    if (QFile::exists(util.getKLogDBFile()))
        QSKIP("A KLog DB already exists: the test is not executed to protect it");
    QVERIFY(QDir().mkpath(util.getHomeDir()));
    DataBase db(Q_FUNC_INFO, "2.4", util.getKLogDBFile());
    QVERIFY2(db.createConnection(Q_FUNC_INFO), "The test DB could not be created");

    // MainWindow keeps the pointer, so it has to outlive this function
    DataProxy_SQLite *dataProxy = new DataProxy_SQLite(Q_FUNC_INFO, "2.4");
    world = new World(dataProxy, Q_FUNC_INFO);

    // Without the DXCC entities KLog asks to update cty.csv instead of adding a QSO
    const QString ctyFile = QFINDTESTDATA("../common/cty.csv");
    QVERIFY2(!ctyFile.isEmpty(), "tests/common/cty.csv not found");
    QVERIFY(world->recreate(ctyFile));
    QVERIFY(world->hasSpecialEntities());

    mainWindow = new MainWindow(dataProxy, world);
}

void tst_MainWindow::init()
{
    mainWindow->init();
}

void tst_MainWindow::test_focusOrder()
{
    // qApplication::setActiveWindow(mainWindow);
    mainWindow->activateWindow();
    mainWindow->mainQSOEntryWidget->setFocus();
    QVERIFY2(mainWindow->mainQSOEntryWidget->hasFocus(), "mainQSOEntriWidget didn't get focus");
}

void tst_MainWindow::test_Constructor()
{
    ////qDebug() << Q_FUNC_INFO;
    // qVERIFY2(mainWindow->showKLogLogWidget, "showKLogLogWidget not created");
    QVERIFY2(mainWindow->showErrorDialog, "showErrorDialog not created");
    QVERIFY2(mainWindow->UDPLogServer, "UDPLogServer not created");
    QVERIFY2(mainWindow->util, "util not created");
    // qVERIFY2(mainWindow->qsoInUI, "qso not created");

    QVERIFY2(mainWindow->showErrorDialog, "showErrorDialog not created");
    QVERIFY2(mainWindow->lotwUtilities, "lotwUtilities not created");
    QVERIFY2(mainWindow->eqslUtilities, "eqslUtilities not created");
    QVERIFY2(mainWindow->elogQRZcom, "elogQRZcom not created");
    // qVERIFY2(mainWindow->elogClublog, "elogClublog not created");
    QVERIFY2(mainWindow->downloadcty, "downloadcty not created");
    QVERIFY2(mainWindow->world, "world not created");
    // qVERIFY2(mainWindow->locator, "locator not created");
    // qVERIFY2(mainWindow->qsoInUI, "qso not created");
    // qVERIFY2(mainWindow->debugFile, "debugFile not created");
    QVERIFY2(mainWindow->dateTime, "dateTime not created");
    // qVERIFY2(mainWindow->awards, "awards not created");
    QVERIFY2(mainWindow->softUpdate, "softUpdate not created");
    QVERIFY2(mainWindow->filemanager, "filemanager not created");
    // qVERIFY2(mainWindow->fileAwardManager, "fileAwardManager not created");
    // qVERIFY2(mainWindow->qsoInUI, "qso not created");
    // qTimer::singleShot(500, this, SLOT(slotTimeOut()));
    ////qDebug() << Q_FUNC_INFO << " - Init";

    //mainWindow->init();
    ////qDebug() << Q_FUNC_INFO << " - Show";
    mainWindow->show();
    ////qDebug() << Q_FUNC_INFO << " - SlotSetup";
    mainWindow->slotSetup();
    ////qDebug() << Q_FUNC_INFO << " - After the SlotSetup";

    // qTest::keyClick(&mainWindow, Qt::Key_Tab);
    // QTest::keyClick(toplevelWidget, Qt::Key_Space); // To close the showWar button
    ////qDebug() << Q_FUNC_INFO << "To be shown";

    ////qDebug() << Q_FUNC_INFO << "To be showed";
    // qTest::mouseClick(toplevelWidget. , Qt::LeftButton);

    ////qDebug() << Q_FUNC_INFO << " - END";
}

void tst_MainWindow::test_Settings()
{
    ////qDebug() << Q_FUNC_INFO;
/*
     QTestEventList events;
    events.addKeyClick('a');
    events.addKeyClick(Qt::Key_Backspace);
    events.addDelay(200);
    QLineEdit *lineEdit = new QLineEdit(myParent);
    // ...
    events.simulate(lineEdit);
    events.simulate(lineEdit);
*/
    //mainWindow->show();
    mainWindow->slotSetup();
    ////qDebug() << Q_FUNC_INFO << " - END";
}


void tst_MainWindow::slotTimeOut()
{
    ////qDebug() << Q_FUNC_INFO;
    QWidget *modalWidget = QApplication::activeModalWidget();
    if (modalWidget->inherits("QMessageBox"))
    {
        ////qDebug() << Q_FUNC_INFO << " Inherits QmessageBox";
                QMessageBox *mb = qobject_cast<QMessageBox *>(modalWidget);
                ////qDebug() << mb->text ();
                // qString msg = mb->informativeText ();
                QString msg = mb->text ();
                QVERIFY2(msg.contains ("Ukraine"), "Show War Message not created");
                QTest::keyClick(mb, Qt::Key_Enter);
    }
    ////qDebug() << Q_FUNC_INFO << " - END";
}

void tst_MainWindow::test_QSOEntry()
{
    ////qDebug() << Q_FUNC_INFO;
    mainWindow->show();
    //mainWindow->mainQSOEntryWidget->setQRZ ("EA4K");
    // qVERIFY2(mainWindow->mainQSOEntryWidget->getQrz () == "EA4K", "Callsign tested wrong");
    ////qDebug() << "Prefix: " << mainWindow->othersTabWidget->getEntityPrefix ();
    ////qDebug() << "Label: " << mainWindow->infoLabel2->text ();
    // qVERIFY2(mainWindow->othersTabWidget->getEntityPrefix () == "EA", "Prefix not properly idenfified");
    // qVERIFY2(mainWindow->infoLabel2->text () == "Spain", "Entity not properly idenfified");
    // qVERIFY2(mainWindow->infoLabel2->text () == "Spadin", "Entity2 not properly idenfified");

/*
 QSignalSpy spy(myCustomObject, SIGNAL(mySignal(int,QString,double)));

 myCustomObject->doSomething(); // trigger emission of the signal

 QList<QVariant> arguments = spy.takeFirst();
 QVERIFY(arguments.at(0).type() == QVariant::Int);
 QVERIFY(arguments.at(1).type() == QVariant::String);
 QVERIFY(arguments.at(2).type() == QVariant::double);

*/
    MainQSOEntryWidget *mainQSOEntryWidget = mainWindow->mainQSOEntryWidget;

    QWidget *testWidget;
    testWidget = mainQSOEntryWidget->manualModeCheckBox;
    QSignalSpy spy(testWidget, SIGNAL(clicked()));
    QSignalSpy spy1(mainQSOEntryWidget, SIGNAL(manualModeSignal(bool)));
    QTest::mouseClick(testWidget, Qt::LeftButton);
    // check the signal was indeed emitted, one time
    QCOMPARE(spy.count(), 1);
    QCOMPARE(spy1.count(), 1);

    QList<QVariant> args = spy1.takeFirst();

    // qVERIFY(args.at(0).type() == QMetaType::Bool);
    QVERIFY(args.at(0).typeId() == QMetaType::Bool);
    if (mainQSOEntryWidget->getManualMode() == true)
    {
        QVERIFY2(args.at(0).toBool () == true, "Manual mode  has been enabled");
    }
    else
    {
        QVERIFY2(args.at(0).toBool () == false, "Manual mode  has been disabled");
    }




    /*
    QTest::keyClick(testWidget, Qt::Key_E);
    QTest::keyClick(testWidget, Qt::Key_A);
    QTest::keyClick(testWidget, Qt::Key_4);
    QTest::keyClick(testWidget, Qt::Key_K);

    ////qDebug() << "Signal count: " << QString::number(spy.count ());
    ////qDebug() << Q_FUNC_INFO << " - reading signal";
    QList<QVariant> arguments = spy.takeFirst();
    ////qDebug() << Q_FUNC_INFO << " - launching signal-1";
    ////qDebug() << "Signal: " << arguments.at(0).toString ();
    ////qDebug() << Q_FUNC_INFO << " - launching signal-2";
    QVERIFY2(arguments.at(0).type() == QVariant::String, "currentQRZSignal wrong type");
    ////qDebug() << Q_FUNC_INFO << " - launching signal-3";
    QVERIFY2(arguments.at(0).toString ()== QString("EA4K"), "currentQRZSignal wrong type");
    ////qDebug() << Q_FUNC_INFO << " - launching signal-4";
    */
    // qVERIFY(arguments.at(1).type() == QVariant::String);
    // qVERIFY(arguments.at(2).type() == QVariant::double);

    // qVERIFY2(mainWindow->mainQSOEntryWidget->getQrz () == "EA4K", "Callsign tested wrong");
    ////qDebug() << Q_FUNC_INFO << " - END";
}

void tst_MainWindow::test_UDPOnSatellite_data()
{
    QTest::addColumn<double>("wsjtxFreq");
    QTest::addColumn<QString>("expectedBand");
    QTest::newRow("same band")  << 2400.040 << "13CM";
    QTest::newRow("other band") << 144.040  << "2M";
}

void tst_MainWindow::test_UDPOnSatellite()
{   // Issue #1170
    QFETCH(double, wsjtxFreq);
    QFETCH(QString, expectedBand);

    MainWindowInputQSO *qsoTab = mainWindow->QSOTabWidget;
    mainWindow->upAndRunning = true;
    mainWindow->manualMode = false;
    mainWindow->modify = false;
    mainWindow->satTabWidget->setKeep(false);
    mainWindow->satTabWidget->setNoSat();
    mainWindow->satTabWidget->setSatName("QO-100");
    QVERIFY(mainWindow->othersTabWidget->isSATPropagation());
    qsoTab->setTXFreq(Frequency(2400.050));
    qsoTab->setRXFreq(Frequency(10489.550));

    auto verifyUI = [&]() {
        QVERIFY(mainWindow->othersTabWidget->isSATPropagation());
        QCOMPARE(mainWindow->satTabWidget->getSatName(), QString("QO-100"));
        QCOMPARE(qsoTab->getTXFreq().toDouble(), wsjtxFreq);
        QCOMPARE(qsoTab->getRXFreq().toDouble(), 10489.550);
        QVERIFY(qsoTab->splitCheckBox->isChecked());
    };

    mainWindow->slotWSJXstatusFromUDPServer(1, "EA4K", wsjtxFreq, "FT8", "-10", "EA5WA", "IM98", "IN80", QString());
    verifyUI();
    if (QTest::currentTestFailed()) return;

    QSO qso;
    qso.setCall("EA4K");
    qso.setMode("FT8");
    qso.setFreq(wsjtxFreq);
    QSO logged;
    logged.copy(qso);
    mainWindow->addSatelliteDataToUDPQso(logged);
    QCOMPARE(logged.getPropMode(), QString("SAT"));
    QCOMPARE(logged.getSatName(), QString("QO-100"));
    QCOMPARE(logged.getFreqTX(), wsjtxFreq);
    QCOMPARE(logged.getFreqRX(), 10489.550);
    QCOMPARE(mainWindow->dataProxy->getBandNameFromFreq(logged.getFreqTX()), expectedBand);
    QCOMPARE(logged.getBandRX(), QString("3CM"));

    mainWindow->populateFormFromUDPQso(qso, QDateTime::currentDateTimeUtc());
    verifyUI();
    if (QTest::currentTestFailed()) return;

    mainWindow->slotClearFromUDPServer(Q_FUNC_INFO);
    verifyUI();
    if (QTest::currentTestFailed()) return;

    // The whole path: received, logged in the DB and form ready for the next one
    const int previousId = mainWindow->dataProxy->getLastQSOid();
    qso.setCall(QString("EA4K/%1").arg(expectedBand == "2M" ? "P" : "M"));
    qso.setDateTimeOn(QDateTime::currentDateTimeUtc());
    mainWindow->wsjtxAutoLog = true;
    mainWindow->slotQSOReceived(qso);
    mainWindow->wsjtxAutoLog = false;
    const int newId = mainWindow->dataProxy->getLastQSOid();
    QVERIFY(newId > previousId);
    QSqlQuery query(QString("SELECT prop_mode, sat_name, freq, freq_rx FROM log WHERE id=%1").arg(newId));
    QVERIFY(query.next());
    QCOMPARE(query.value(0).toString(), QString("SAT"));
    QCOMPARE(query.value(1).toString(), QString("QO-100"));
    QCOMPARE(query.value(2).toDouble(), wsjtxFreq);
    QCOMPARE(query.value(3).toDouble(), 10489.550);
    verifyUI();
    QVERIFY(!mainWindow->othersTabWidget->getKeep());
}

void tst_MainWindow::test_UDPTerrestrial()
{   // Without satellite WSJT-X still drives both frequencies
    mainWindow->upAndRunning = true;
    mainWindow->manualMode = false;
    mainWindow->modify = false;
    mainWindow->satTabWidget->setNoSat();
    QVERIFY(!mainWindow->othersTabWidget->isSATPropagation());

    mainWindow->slotWSJXstatusFromUDPServer(1, "EA4K", 14.074, "FT8", "-10", "EA5WA", "IM98", "IN80", QString());
    QCOMPARE(mainWindow->QSOTabWidget->getTXFreq().toDouble(), 14.074);
    QCOMPARE(mainWindow->QSOTabWidget->getRXFreq().toDouble(), 14.074);

    QSO qso;
    qso.setFreq(14.074);
    mainWindow->addSatelliteDataToUDPQso(qso);
    QVERIFY(qso.getPropMode().isEmpty());
    QVERIFY(qso.getSatName().isEmpty());
}

void tst_MainWindow::test_SetupKeepsSatellite()
{   // Issue #1170: accepting the Setup reloads the satellites
    MainWindowInputQSO *qsoTab = mainWindow->QSOTabWidget;
    mainWindow->upAndRunning = true;
    mainWindow->manualMode = false;
    mainWindow->modify = false;
    mainWindow->satTabWidget->setNoSat();
    mainWindow->satTabWidget->setSatName("QO-100");
    qsoTab->setTXFreq(Frequency(2400.050));
    qsoTab->setRXFreq(Frequency(10489.550));

    mainWindow->slotSetupDialogFinished(QDialog::Accepted);
    mainWindow->slotWSJXstatusFromUDPServer(1, "EA4K", 2400.040, "FT8", "-10", "EA5WA", "IM98", "IN80", QString());

    QCOMPARE(mainWindow->satTabWidget->getSatName(), QString("QO-100"));
    QVERIFY(mainWindow->othersTabWidget->isSATPropagation());
    QVERIFY(qsoTab->splitCheckBox->isChecked());
    QCOMPARE(qsoTab->getTXFreq().toDouble(), 2400.040);
    QCOMPARE(qsoTab->getRXFreq().toDouble(), 10489.550);

    mainWindow->satTabWidget->setNoSat();
    mainWindow->satTabWidget->refreshData();
    QVERIFY(!mainWindow->othersTabWidget->isSATPropagation());
}

void tst_MainWindow::test_UDPStationJustLogged()
{   // WSJT-X keeps sending the station after the QSO is logged
    mainWindow->upAndRunning = true;
    mainWindow->manualMode = false;
    mainWindow->modify = false;
    mainWindow->satTabWidget->setNoSat();
    MainQSOEntryWidget *entry = mainWindow->mainQSOEntryWidget;

    auto status = [&](const QString &call, double freq, const QString &mode) {
        mainWindow->slotWSJXstatusFromUDPServer(1, call, freq, mode, "-10", "EA5WA", "IM98", "IN80", QString());
    };
    auto logQSO = [&](const QString &mode) {
        QSO qso;
        qso.setCall("EA4K");
        qso.setMode(mode);
        qso.setFreq(14.074);
        qso.setDateTimeOn(QDateTime::currentDateTimeUtc());
        const int previousId = mainWindow->dataProxy->getLastQSOid();
        mainWindow->dupeSlotInSeconds = 0;
        mainWindow->wsjtxAutoLog = true;
        mainWindow->slotQSOReceived(qso);
        mainWindow->wsjtxAutoLog = false;
        QVERIFY(mainWindow->dataProxy->getLastQSOid() > previousId);
        QCOMPARE(entry->getQrz(), QString());
    };
    auto logIt = [&]() {
        logQSO("FT8");
        if (QTest::currentTestFailed()) return;
        status("EA4K", 14.074, "FT8");
        status("EA4K", 14.075, "FT8");
        QCOMPARE(entry->getQrz(), QString());       // Still the same QSO: not shown
    };

    status("EA4K", 14.074, "FT8");
    QCOMPARE(entry->getQrz(), QString("EA4K"));

    logIt();
    if (QTest::currentTestFailed()) return;
    status("EA1RX", 14.074, "FT8");                 // Another station...
    QCOMPARE(entry->getQrz(), QString("EA1RX"));
    status("EA4K", 14.074, "FT8");                  // ... and back to the first one
    QCOMPARE(entry->getQrz(), QString("EA4K"));

    QTest::qWait(1100);
    logIt();
    if (QTest::currentTestFailed()) return;
    status("EA4K", 7.074, "FT8");                   // Same station, another band
    QCOMPARE(entry->getQrz(), QString("EA4K"));

    QTest::qWait(1100);
    logIt();
    if (QTest::currentTestFailed()) return;
    status(QString(), 14.074, "FT8");               // Cleared and selected again
    status("EA4K", 14.074, "FT8");
    QCOMPARE(entry->getQrz(), QString("EA4K"));

    QTest::qWait(1100);
    logQSO("SSB");                                  // Not worked with WSJT-X...
    if (QTest::currentTestFailed()) return;
    status("EA4K", 14.074, "FT8");                  // ... so the first Status is another QSO
    QCOMPARE(entry->getQrz(), QString("EA4K"));

    QTest::qWait(1100);
    logQSO("FT4");                                  // A submode, WSJT-X only sends its name
    if (QTest::currentTestFailed()) return;
    status("EA4K", 14.074, "FT4");
    QCOMPARE(entry->getQrz(), QString());
    status("EA4K", 14.074, "FT8");
    QCOMPARE(entry->getQrz(), QString("EA4K"));
}

void tst_MainWindow::test_UDPReportReceived()
{   // WSJT-X sends the report we receive in the decodes, not in the Status
    mainWindow->upAndRunning = true;
    mainWindow->manualMode = false;
    mainWindow->modify = false;
    mainWindow->satTabWidget->setNoSat();
    MainQSOEntryWidget *entry = mainWindow->mainQSOEntryWidget;
    MainWindowInputQSO *qsoTab = mainWindow->QSOTabWidget;
    const QDateTime now = QDateTime::currentDateTimeUtc();

    auto status = [&](const QString &call) {
        mainWindow->slotWSJXstatusFromUDPServer(1, call, 14.074, "FT8", "-10", "EA5WA", "IM98", "IN80", QString());
    };

    entry->setDateTime(now.addSecs(-7200));         // Left by a previous QSO
    status("EA7ZZ");
    QVERIFY(qAbs(entry->getDateTime().secsTo(now)) < 120);
    QCOMPARE(qsoTab->getRSTRX(), QString("0"));
    mainWindow->slotUDPReportReceived("EA1RX", "-15", now);     // Not the one in the form...
    QCOMPARE(qsoTab->getRSTRX(), QString("0"));
    mainWindow->slotUDPReportReceived("EA7ZZ", "-06", now);
    QCOMPARE(qsoTab->getRSTRX(), QString("-06"));
    status("EA7ZZ");
    QCOMPARE(qsoTab->getRSTRX(), QString("-06"));

    status("EA1RX");                                // ... but it is used when it is selected
    QCOMPARE(qsoTab->getRSTRX(), QString("-15"));
    status("EA3ABC");
    QCOMPARE(qsoTab->getRSTRX(), QString("0"));
    mainWindow->slotUDPReportReceived("EA3ABC", "+03", now.addSecs(-3600));     // Replayed decode
    QCOMPARE(qsoTab->getRSTRX(), QString("0"));
}

void tst_MainWindow::test_UDPLateQSO()
{   // The QSO is added in KLog before logging it in WSJT-X. A station not used by the
    // other tests, or the QSO would be a dupe of theirs.
    mainWindow->upAndRunning = true;
    mainWindow->manualMode = false;
    mainWindow->modify = false;
    mainWindow->wsjtxAutoLog = false;
    mainWindow->satTabWidget->setNoSat();
    MainQSOEntryWidget *entry = mainWindow->mainQSOEntryWidget;
    const QDateTime now = QDateTime::currentDateTimeUtc();

    mainWindow->slotWSJXstatusFromUDPServer(1, "EA7ZY", 14.074, "FT8", "-10", "EA5WA", "IM98", "IN80", QString());
    mainWindow->slotUDPReportReceived("EA7ZY", "-06", now);
    const int previousId = mainWindow->dataProxy->getLastQSOid();
    entry->slotOKButtonClicked();
    const int newId = mainWindow->dataProxy->getLastQSOid();
    QVERIFY(newId > previousId);
    QSqlQuery query(QString("SELECT rst_rcvd FROM log WHERE id=%1").arg(newId));
    QVERIFY(query.next());
    QCOMPARE(query.value(0).toString(), QString("-06"));

    auto logInWSJTX = [&](const QString &mode) {
        mainWindow->statusBar()->clearMessage();
        QSO late;
        late.setCall("EA7ZY");
        late.setMode(mode);
        late.setFreq(14.074);
        late.setDateTimeOn(now.addSecs(-3600));
        mainWindow->slotQSOReceived(late);
    };

    logInWSJTX("FT8");                              // The same QSO: skipped, but not silently
    QCOMPARE(entry->getQrz(), QString());
    QVERIFY(qAbs(entry->getDateTime().secsTo(now)) < 120);
    QCOMPARE(mainWindow->dataProxy->getLastQSOid(), newId);
    QVERIFY(mainWindow->statusBar()->currentMessage().contains("EA7ZY"));

    logInWSJTX("FT4");                              // Same call and band, another mode
    QCOMPARE(entry->getQrz(), QString("EA7ZY"));
    QCOMPARE(entry->getMode(), QString("FT4"));
    mainWindow->slotClearButtonClicked(Q_FUNC_INFO);
    QCOMPARE(entry->getQrz(), QString());

    QVERIFY(query.exec(QString("DELETE FROM log WHERE id=%1").arg(newId)));
    logInWSJTX("FT8");                              // Deleted in KLog and logged again
    QCOMPARE(entry->getQrz(), QString("EA7ZY"));
    mainWindow->slotClearButtonClicked(Q_FUNC_INFO);
}

void tst_MainWindow::test_AddOnSatellite_data()
{
    QTest::addColumn<bool>("keep");
    QTest::addColumn<QString>("call");
    QTest::newRow("keep this data") << true << "EA7ZX";
    QTest::newRow("do not keep") << false << "EA7ZW";
}

void tst_MainWindow::test_AddOnSatellite()
{   // Clicking Add, the satellite is only kept if the user asks for it
    QFETCH(bool, keep);
    QFETCH(QString, call);
    mainWindow->upAndRunning = true;
    mainWindow->manualMode = false;
    mainWindow->modify = false;
    mainWindow->wsjtxAutoLog = false;
    MainWindowInputQSO *qsoTab = mainWindow->QSOTabWidget;

    const QList<QCheckBox *> keepBoxes = mainWindow->satTabWidget->findChildren<QCheckBox *>();
    QCOMPARE(keepBoxes.count(), 1);                 // Keep this data
    mainWindow->satTabWidget->setNoSat();
    keepBoxes.first()->setChecked(keep);
    mainWindow->satTabWidget->setSatName("QO-100");
    mainWindow->slotSetPropModeFromSat("SAT", keep);
    qsoTab->setRXFreq(Frequency(10489.550));

    auto status = [&](const QString &_call) {
        mainWindow->slotWSJXstatusFromUDPServer(1, _call, 2400.040, "FT8", "-10", "EA5WA", "IM98", "IN80", QString());
    };
    status(call);
    const int previousId = mainWindow->dataProxy->getLastQSOid();
    mainWindow->mainQSOEntryWidget->slotOKButtonClicked();
    const int newId = mainWindow->dataProxy->getLastQSOid();
    QVERIFY(newId > previousId);
    QSqlQuery query(QString("SELECT prop_mode, sat_name FROM log WHERE id=%1").arg(newId));
    QVERIFY(query.next());
    QCOMPARE(query.value(0).toString(), QString("SAT"));
    QCOMPARE(query.value(1).toString(), QString("QO-100"));

    status("EA1RX");                                // The next QSO
    QCOMPARE(mainWindow->othersTabWidget->isSATPropagation(), keep);
    QCOMPARE(mainWindow->satTabWidget->getSatName(), keep ? QString("QO-100") : QString());
    QCOMPARE(qsoTab->getTXFreq().toDouble(), 2400.040);
    if (keep)
        QCOMPARE(qsoTab->getRXFreq().toDouble(), 10489.550);

    keepBoxes.first()->setChecked(false);
    mainWindow->othersTabWidget->setKeep(false);
    mainWindow->satTabWidget->setNoSat();
    mainWindow->slotClearButtonClicked(Q_FUNC_INFO);
}

QTEST_MAIN(tst_MainWindow)
#include "tst_mainwindow.moc"
