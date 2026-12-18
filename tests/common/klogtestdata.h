#ifndef KLOG_TESTS_COMMON_KLOGTESTDATA_H
#define KLOG_TESTS_COMMON_KLOGTESTDATA_H
/***************************************************************************
                          klogtestdata.h  -  description
                             -------------------
    copyright            : (C) 2026 by Jaime Robles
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

// Helpers shared by the unit tests.
//
// Every test runs with its own empty HOME (see tests/CMakeLists.txt), so it
// never touches the developer's real ~/.klog. Some tests need the DXCC entity
// data that KLog loads from cty.csv, and that file is not in the repository
// yet, so those tests are skipped (not failed) until it is.

#include <QFile>
#include <QtTest>
#include "../../src/utilities.h"

// Use at the start of a test function that needs the DXCC entity data.
#define KLOG_REQUIRE_CTY_DATA()                                                    \
    do {                                                                           \
        Utilities klogTestUtil_(Q_FUNC_INFO);                                      \
        if (!QFile::exists(klogTestUtil_.getCTYFile()))                            \
            QSKIP("Needs the DXCC entity data (cty.csv) in the test HOME, "        \
                  "which is not shipped with the tests yet");                      \
    } while (false)

#endif // KLOG_TESTS_COMMON_KLOGTESTDATA_H
