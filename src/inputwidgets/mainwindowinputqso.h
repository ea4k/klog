#ifndef KLOG_INPUTWIDGETS_MAINWINDOWINPUTQSO_H
#define KLOG_INPUTWIDGETS_MAINWINDOWINPUTQSO_H
/***************************************************************************
                          mainwindowinputqso.h  -  description
                             -------------------
    begin                : may 2021
    copyright            : (C) 2021 by Jaime Robles
    email                : jaime@robles.es
 ***************************************************************************/

/*****************************************************************************
 * This file is part of KLog.                                                *
 *                                                                           *
 *    KLog is free software: you can redistribute it and/or modify           *
 *    it under the terms of the GNU General Public License as published by   *
 *    the Free Software Foundation, either version 3 of the License, or      *
 *    (at your option) any later version.                                    *
 *                                                                           *
 *    KLog is distributed in the hope that it will be useful,                *
 *    but WITHOUT ANY WARRANTY; without even the implied warranty of         *
 *    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the          *
 *    GNU General Public License for more details.                           *
 *                                                                           *
 *    You should have received a copy of the GNU General Public License      *
 *    along with KLog.  If not, see <https://www.gnu.org/licenses/>.         *
 *                                                                           *
 *****************************************************************************/
//
// This class implement the tab of the mainwindow that supports the QSL options
//

#include <QWidget>
#include <QtWidgets>
#include "../dataproxy_sqlite.h"
//#include "../locator.h"
#include "../frequency.h"
#include "../qso.h"
#include "../utilities.h"

class MainWindowInputQSO : public QWidget
{
    Q_OBJECT
    friend class tst_MainWindowInputQSO;
    friend class tst_MainWindow;

public:
    explicit MainWindowInputQSO(DataProxy_SQLite *dp, QWidget *parent = nullptr);
    ~MainWindowInputQSO();
    void setDarkMode (const bool _dm);
    void setPaletteRightName(const bool _ok);
    void setPaletteRightQTH(const bool _ok);
    void setPaletteRightDXLocator(const bool _ok);

    QString getDXLocator();
    void setDXLocator(const QString &_loc, bool _completing = false);
    void setNewGrid(const bool _new, const QString &_text = QString());   // Turns the DX Locator label into a red "New Locator..." when the grid is new

    QString getName();
    void setName(const QString &_st, bool _completing = false);

    QString getQTH();
    void setQTH(const QString &_st, bool _completing = false);

    void setRSTToMode(const QString &_m, const bool _reading = true);

    QString getRSTTX();
    void setRSTTX(const QString &_st);
    QString getRSTRX();
    void setRSTRX(const QString &_st);

    Frequency getTXFreq();
    void setTXFreq(const Frequency &_ft);

    Frequency getRXFreq();
    void setRXFreq(const Frequency &_ft);
    void setSplit(const bool _split);

    void setPropModeFromSat(const QString &_p);

    double getRXPwr();
    void setRXPwr(const double _pw);

    void setModifying(const bool _m);
    void receiveFocus();

    QString getComment();
    void setComment(const QString &_st);
    bool getKeepComment();
    void setKeepComment(bool _b);

    void clear();
    void cleanQRZCOM(const bool _dataFromQRZCOM);
    void clearName();
    void clearQTH();
    void clearDXLocator();

    QSO getQSOData(QSO _qso);
    void setQSOData(const QSO &_qso);


signals:
    void returnPressed();
    void dxLocatorChanged(QString _loc);
    void rxFreqChanged(Frequency _f);
    //void rxFreqChangedForSat(double _f);
    //void txFreqBeingChanged(bool _f);
    void txFreqChanged(Frequency _f);
    void handOverFocusSignal();
    void splitChanged(bool _split);
    //void txFreqChangedForSat(double _f);

private slots:
    void slotReturnPressed();
    void slotLocatorTextChanged();
    void slotFreqTXChanged(const double _f);
    void slotFreqRXChanged(const double _f);
    void slotSplitClicked();
    //void slotPaletteChanged(QPalette _p);

private:
    bool eventFilter(QObject *object, QEvent *event);
    void createUI();
    void setDefaultData();
    bool getDarkMode();
    //oid setSplitCheckBox();
    void readDarkMode();


    QLineEdit *rstTXLineEdit, *rstRXLineEdit, *qthLineEdit, *locatorLineEdit, *nameLineEdit;
    QLineEdit *commentLineEdit;
    QLabel *locLabel;           // DX Locator label; turns into a red "New Locator" when the grid is new
    QDoubleSpinBox *rxPowerSpinBox,  *txFreqSpinBox, *rxFreqSpinBox;
    QCheckBox *splitCheckBox;
    QCheckBox *keepCommentCheckBox;

    //Locator *locator;

    DataProxy_SQLite *dataProxy;
    Utilities *util;

    QPalette palRed, palBlack, palWhite; // To paint Text in red or black(normal)

    bool rxFreqBeingAutoChanged, txFreqBeingAutoChanged, isSATPropagation;
    QString propMode;
    Frequency freqTX, freqRX;
    bool modify, completedWithPreviousName, completedWithPreviousQTH, completedWithPreviousLocator;
    bool darkMode;
     bool fillingQSO;        // TRUE just when a QSO is being written in the UI from a qsoToEdit
};

#endif // MAINWINDOWINPUTQSO_H
