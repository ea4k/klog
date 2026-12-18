cmake_minimum_required(VERSION 3.22)
project(KLog VERSION 2.6.1 LANGUAGES CXX)
set(APP_PKGVERSION "2.6.1")

set(CMAKE_POSITION_INDEPENDENT_CODE ON)
add_compile_definitions(KLOG_USE_VERSION_H)

# Disallow in-source builds
if("${CMAKE_SOURCE_DIR}" STREQUAL "${CMAKE_BINARY_DIR}")
  message(FATAL_ERROR "In-source builds are not allowed. Use: cmake -S . -B build")
endif()

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Set build output directories for binaries and libraries
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")

# Ensure consistency across multi-config generators (MSVC, Xcode)
foreach(cfg IN ITEMS Debug Release RelWithDebInfo MinSizeRel)
  string(TOUPPER "${cfg}" cfgU)
  set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_${cfgU} "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}")
  set(CMAKE_LIBRARY_OUTPUT_DIRECTORY_${cfgU} "${CMAKE_LIBRARY_OUTPUT_DIRECTORY}")
  set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY_${cfgU} "${CMAKE_ARCHIVE_OUTPUT_DIRECTORY}")
endforeach()

# Generate version.h into the build directory
file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/src")
set(APP_VERSION "${PROJECT_VERSION}")


configure_file(
  "${CMAKE_CURRENT_SOURCE_DIR}/src/version.h.in"
  "${CMAKE_BINARY_DIR}/src/version.h"
  @ONLY
)

# OS Detection and Hamlib path setup for Windows
if(WIN32)
    message(STATUS "Operating System: Windows")
    # windows.h (pulled in by the Hamlib headers) defines min() and max()
    # macros that break Qt headers such as QtCharts (QValueAxis::min()).
    add_compile_definitions(NOMINMAX)
elseif(APPLE)
    message(STATUS "Operating System: macOS")
elseif(UNIX)
    message(STATUS "Operating System: Linux/Unix")
endif()

# Set default build type
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

# Find required Qt6 modules
find_package(Qt6 REQUIRED COMPONENTS
    Charts Concurrent Core Gui Location Network Positioning
    PrintSupport Qml Quick QuickWidgets SerialPort Sql Widgets
)

qt_standard_project_setup()

# Standard GNU/FHS install paths.
# Provides: CMAKE_INSTALL_BINDIR, CMAKE_INSTALL_DATADIR,
#           CMAKE_INSTALL_MANDIR, CMAKE_INSTALL_DOCDIR, etc.
if(UNIX AND NOT APPLE)
    include(GNUInstallDirs)
    # Debian Policy §12.3: docs must live under share/doc/<lowercase-package>.
    # Override the CMake default, which would use PROJECT_NAME = "KLog" (uppercase).
    set(CMAKE_INSTALL_DOCDIR "${CMAKE_INSTALL_DATADIR}/doc/klog")
endif()



# --- BUILD TARGETS ---
add_subdirectory(src)

# Option to enable/disable tests
option(BUILD_TESTING "Build the testing tree." OFF)
if(NOT BUILD_TESTING)
    message(WARNING "BUILD_TESTING OFF")
endif()
if(BUILD_TESTING)
    enable_testing()
    add_subdirectory(tests)
endif()

# Add this right after
option(KLOG_COVERAGE "Enable test coverage instrumentation" ON)

if(KLOG_COVERAGE)
    if(NOT BUILD_TESTING)
        message(WARNING "KLOG_COVERAGE=ON but BUILD_TESTING=OFF — no tests to cover")
    endif()
    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU")
        add_compile_options(--coverage -fprofile-arcs -ftest-coverage)
        add_link_options(--coverage)
    elseif(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
        add_compile_options(-fprofile-instr-generate -fcoverage-mapping)
        add_link_options(-fprofile-instr-generate)
    else()
        message(WARNING "KLOG_COVERAGE=ON but compiler ${CMAKE_CXX_COMPILER_ID} is not supported")
    endif()
endif()

# --- CPACK CONFIGURATION ---
# Naming convention:
#   Linux  : klog-<version>  (lowercase, Debian Policy §2.1)
#   Windows: KLog-<version>  (mixed case, matches application name)
#   macOS  : KLog-<version>  (mixed case, matches bundle name)
if(UNIX AND NOT APPLE)
    set(CPACK_PACKAGE_NAME "klog")
else()
    set(CPACK_PACKAGE_NAME "KLog")
endif()

set(CPACK_PACKAGE_VENDOR "Jaime Robles")
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "KLog - The Ham Radio Logging Program")
set(CPACK_PACKAGE_HOMEPAGE_URL "https://github.com/ea4k/klog")
set(CPACK_PACKAGE_CONTACT "jaime@robles.es")

# Platform-specific installers
if(WIN32)
    set(CPACK_GENERATOR "NSIS")
elseif(APPLE)
    set(CPACK_GENERATOR "DragNDrop")
else()
    set(CPACK_GENERATOR "DEB;TGZ")
    set(CPACK_DEBIAN_PACKAGE_MAINTAINER "Jaime Robles <jaime@robles.es>")
    set(CPACK_DEBIAN_PACKAGE_SECTION "hamradio")
    set(CPACK_DEBIAN_PACKAGE_HOMEPAGE "https://github.com/ea4k/klog")
    set(CPACK_DEBIAN_PACKAGE_PRIORITY "optional")
    set(CPACK_DEBIAN_PACKAGE_DEPENDS
        "libqt6core6t64 | libqt6core6, \
         libqt6gui6, \
         libqt6widgets6, \
         libqt6network6, \
         libqt6charts6, \
         libqt6serialport6, \
         libqt6sql6-sqlite, \
         libqt6location6, \
         libqt6positioning6, \
         libqt6qml6, \
         libqt6quick6, \
         qml6-module-qtlocation, \
         qml6-module-qtquick-window, \
         qml6-module-qtquick, \
         qml6-module-qtquick-controls")
endif()

# License file configuration
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/COPYING")
    set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_CURRENT_SOURCE_DIR}/COPYING")
endif()

include(CPack)


