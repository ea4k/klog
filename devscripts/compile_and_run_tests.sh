#!/bin/bash
#***************************************************************************
#
#                         compile_and_run_tests.sh
#                          -------------------
#    begin                : dec 2026
#    copyright            : (C) 2026 by Jaime Robles
#    email                : jaime@robles.es
#
#*****************************************************************************
# * This file is part of KLog.                                               *
# *                                                                           *
# *    KLog is free software: you can redistribute it and/or modify           *
# *    it under the terms of the GNU General Public License as published by   *
# *    the Free Software Foundation, either version 3 of the License, or      *
# *    (at your option) any later version.                                    *
# *                                                                           *
# *    KLog is distributed in the hope that it will be useful,                *
# *    but WITHOUT ANY WARRANTY; without even the implied warranty of         *
# *    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the          *
# *    GNU General Public License for more details.                           *
# *                                                                           *
# *    You should have received a copy of the GNU General Public License      *
# *    along with KLog.  If not, see <https://www.gnu.org/licenses/>.         *
# *                                                                           *
# *****************************************************************************/
#
# Configures, builds and runs the KLog unit tests.
#
# It must be run from the root of the KLog repository:
#
#   cd klog
#   devscripts/compile_and_run_tests.sh [options] [test_regex]
#
# The tests are always configured from the repository root, because the
# test CMakeLists.txt files rely on the Qt modules found by the main
# CMakeLists.txt (configuring tests/ on its own fails, e.g. with
# "QSqlDatabase: No such file or directory").
#
# Arguments:
#   test_regex        Only build and run the tests whose name matches this
#                     regular expression (e.g. "tst_adif" or "adif|database").
#                     By default, all the tests are built and run.
#
# Options:
#   -c, --clean       Remove the build directory before configuring.
#   -b, --build-dir   Build directory (default: build-tests).
#   -j, --jobs N      Number of parallel jobs (default: number of CPUs).
#       --coverage    Build with coverage instrumentation (KLOG_COVERAGE=ON).
#       --qt-dir DIR  Qt installation to use, e.g. ~/Qt/6.9.1/macos. Also taken
#                     from the QT_DIR environment variable.
#   -h, --help        Show this help.
#
# Qt is found in this order: --qt-dir / QT_DIR, the newest version installed by
# the Qt online installer under ~/Qt (the one Qt Creator uses), and finally the
# Qt installed in the system (e.g. Debian/Ubuntu packages).
#
# Examples:
#   devscripts/compile_and_run_tests.sh                    # all the tests
#   devscripts/compile_and_run_tests.sh tst_adif           # only tst_adif
#   devscripts/compile_and_run_tests.sh -c "adif|database" # clean build, two tests
#
# Requirements (Debian/Ubuntu example):
#   sudo apt install cmake ninja-build libhamlib-dev \
#        qt6-base-dev qt6-tools-dev libqt6serialport6-dev \
#        libqt6charts6-dev qt6-location-dev
# --------------------------------------------------------------------------

set -euo pipefail

usage()
{
    sed -n '/^# Configures, builds/,/^# ----/p' "$0" | sed 's/^# \{0,1\}//; /^----/d'
}

die()
{
    echo "ERROR: $*" >&2
    exit 1
}

# ---------------------------------------------------------------------------
# Arguments
# ---------------------------------------------------------------------------
CLEAN=false
BUILD_DIR="build-tests"
JOBS="$(nproc 2>/dev/null || sysctl -n hw.ncpu 2>/dev/null || echo 2)"
COVERAGE=OFF
QT_PREFIX="${QT_DIR:-}"
TEST_REGEX=""

while [ $# -gt 0 ]; do
    case "$1" in
        -c|--clean)     CLEAN=true ;;
        -b|--build-dir) [ $# -ge 2 ] || die "$1 needs a value"; BUILD_DIR="$2"; shift ;;
        -j|--jobs)      [ $# -ge 2 ] || die "$1 needs a value"; JOBS="$2"; shift ;;
        --coverage)     COVERAGE=ON ;;
        --qt-dir)       [ $# -ge 2 ] || die "$1 needs a value"; QT_PREFIX="$2"; shift ;;
        -h|--help)      usage; exit 0 ;;
        -*)             die "Unknown option: $1 (use --help)" ;;
        *)              [ -z "$TEST_REGEX" ] || die "Only one test_regex is allowed"
                        TEST_REGEX="$1" ;;
    esac
    shift
done

[[ "$JOBS" =~ ^[1-9][0-9]*$ ]] || die "--jobs must be a positive number, got '$JOBS'"

# ---------------------------------------------------------------------------
# It must be run from the root of the repository
# ---------------------------------------------------------------------------
if [ ! -f "CMakeLists.txt" ] || [ ! -d "src" ] || [ ! -d "tests" ] \
   || [ ! -f "devscripts/compile_and_run_tests.sh" ]; then
    die "Run this script from the root of the KLog repository:
       cd klog && devscripts/compile_and_run_tests.sh"
fi
REPO_ROOT="$PWD"

# ---------------------------------------------------------------------------
# Tools
# ---------------------------------------------------------------------------
command -v cmake >/dev/null || die "cmake not found"
command -v ctest >/dev/null || die "ctest not found"

# Qt: --qt-dir / QT_DIR, else the newest one from the Qt online installer
# (~/Qt/<version>/<platform>), else the system one (nothing to pass to CMake).
if [ -z "$QT_PREFIX" ]; then
    QT_PREFIX="$(
        for candidate in "$HOME"/Qt/[0-9]*/macos "$HOME"/Qt/[0-9]*/gcc_64 "$HOME"/Qt/[0-9]*/gcc_arm64 \
                         "$HOME"/Qt/[0-9]*/linux_gcc_64 "$HOME"/Qt/[0-9]*/linux_gcc_arm64; do
            [ -f "$candidate/lib/cmake/Qt6/Qt6Config.cmake" ] || continue
            version="$(basename "$(dirname "$candidate")")"
            printf '%s\t%s\n' "$version" "$candidate"
        done | sort -t. -k1,1n -k2,2n -k3,3n | tail -n 1 | cut -f2-
    )"
fi
if [ -n "$QT_PREFIX" ]; then
    QT_PREFIX="${QT_PREFIX%/}"
    [ -f "$QT_PREFIX/lib/cmake/Qt6/Qt6Config.cmake" ] \
        || die "No Qt6 found in '$QT_PREFIX' (missing lib/cmake/Qt6/Qt6Config.cmake)"
    # CMake reads CMAKE_PREFIX_PATH from the environment too
    export CMAKE_PREFIX_PATH="$QT_PREFIX${CMAKE_PREFIX_PATH:+:$CMAKE_PREFIX_PATH}"
    export PATH="$QT_PREFIX/bin:$PATH"
fi

# Ninja shipped with the Qt online installer, if it is not in the PATH
if ! command -v ninja >/dev/null && [ -x "$HOME/Qt/Tools/Ninja/ninja" ]; then
    export PATH="$HOME/Qt/Tools/Ninja:$PATH"
fi

# Note: this script must also run with the bash 3.2 shipped with macOS and with
# BSD tools: no mapfile, no "find -printf" and no empty arrays with "set -u".
GENERATOR="Unix Makefiles"
if command -v ninja >/dev/null; then
    GENERATOR="Ninja"
fi

# An existing build dir configured with another generator can't be reused
if [ -f "$BUILD_DIR/CMakeCache.txt" ]; then
    CACHED_GEN="$(sed -n 's/^CMAKE_GENERATOR:INTERNAL=//p' "$BUILD_DIR/CMakeCache.txt")"
    if [ "$CACHED_GEN" != "$GENERATOR" ]; then
        echo "INFO: $BUILD_DIR was configured with '$CACHED_GEN', cleaning it."
        CLEAN=true
    fi
fi

# ---------------------------------------------------------------------------
# Test targets to build
# ---------------------------------------------------------------------------
ALL_TESTS=""
for dir in tests/tst_*/; do
    [ -d "$dir" ] && ALL_TESTS="$ALL_TESTS $(basename "$dir")"
done

TARGETS=""
if [ -n "$TEST_REGEX" ]; then
    for test in $ALL_TESTS; do
        if printf '%s\n' "$test" | grep -Eq -- "$TEST_REGEX"; then
            TARGETS="$TARGETS $test"
        fi
    done
    # shellcheck disable=SC2086 # one test name per line
    [ -n "$TARGETS" ] || die "No test matches '$TEST_REGEX'. Available tests:
$(printf '  %s\n' $ALL_TESTS)"
else
    TARGETS="build_tests"
fi
TARGETS="${TARGETS# }"

echo "------------------------------------------------------------"
echo "  KLog tests"
echo "  Repo     : $REPO_ROOT"
echo "  Build dir: $BUILD_DIR"
echo "  CMake    : $(cmake --version | head -1)"
echo "  Generator: $GENERATOR"
echo "  Qt       : ${QT_PREFIX:-system}"
echo "  Jobs     : $JOBS"
echo "  Coverage : $COVERAGE"
echo "  Tests    : ${TEST_REGEX:-all}"
echo "------------------------------------------------------------"

# ---------------------------------------------------------------------------
# Configure
# ---------------------------------------------------------------------------
if [ "$CLEAN" = true ]; then
    echo "==> Cleaning $BUILD_DIR..."
    rm -rf -- "$BUILD_DIR"
fi

echo "==> Configuring..."
cmake -S . -B "$BUILD_DIR" -G "$GENERATOR" \
    -DCMAKE_BUILD_TYPE=Debug \
    -DBUILD_TESTING=ON \
    -DKLOG_COVERAGE="$COVERAGE"

# ---------------------------------------------------------------------------
# Build
# ---------------------------------------------------------------------------
echo ""
echo "==> Building: $TARGETS"
# shellcheck disable=SC2086 # TARGETS is a list of target names without spaces
cmake --build "$BUILD_DIR" --target $TARGETS -j "$JOBS"

# ---------------------------------------------------------------------------
# Run
# ---------------------------------------------------------------------------
echo ""
echo "==> Running tests..."
CTEST_FILTER="${TEST_REGEX:-.}"

# QT_QPA_PLATFORM is also set per test in CMake; exported here as a fallback
# so the GUI tests never try to open a display.
export QT_QPA_PLATFORM="${QT_QPA_PLATFORM:-offscreen}"

if ctest --test-dir "$BUILD_DIR" --output-on-failure -j "$JOBS" -R "$CTEST_FILTER"; then
    echo ""
    echo "==> All tests passed."
else
    RC=$?
    echo ""
    echo "==> Some tests FAILED (see the output above)." >&2
    exit "$RC"
fi
