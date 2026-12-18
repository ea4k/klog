enable_testing()

# Collect all test executable names and add their subdirectories
file(GLOB TEST_SUBDIRS RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} "tst_*")
set(ALL_TEST_TARGETS "")
foreach(subdir ${TEST_SUBDIRS})
    if(IS_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/${subdir}")
        add_subdirectory(${subdir})
        list(APPEND ALL_TEST_TARGETS ${subdir})
    endif()
endforeach()

# Custom target to build all tests at once: cmake --build build --target build_tests
add_custom_target(build_tests DEPENDS ${ALL_TEST_TARGETS})

# NOTE: QT_QPA_PLATFORM=offscreen is set via set_tests_properties() in each
# test subdirectory's CMakeLists.txt (right after add_test).  CMake's
# set_tests_properties() only works on tests defined in the *same* directory
# scope, so it must live in the subdirectory, not here.

# --- One isolated HOME per test ---------------------------------------------
# KLog keeps its DB, config and cty.csv in $HOME/.klog (%USERPROFILE%\klog on
# Windows). Without this the tests read and write the developer's real logbook,
# share one DB when ctest runs them in parallel, and on a clean machine (CI)
# opening the DB fails with a modal QMessageBox that blocks until the timeout.
#
# The klog_reset_test_homes fixture recreates an empty home for every test at
# the start of each ctest run, so results never depend on a previous run.
# ENVIRONMENT_MODIFICATION keeps the ENVIRONMENT each subdirectory already sets.
# set_property(TEST ... DIRECTORY ...) needs CMake 3.28.
if(CMAKE_VERSION VERSION_LESS 3.28)
    message(WARNING "CMake 3.28 or newer is needed to give each test its own HOME. "
                    "With CMake ${CMAKE_VERSION} the tests use your real KLog folder.")
else()
    set(KLOG_TEST_HOME_ROOT "${CMAKE_CURRENT_BINARY_DIR}/test-home")
    set(_klog_isolated_tests "")
    foreach(subdir IN LISTS ALL_TEST_TARGETS)
        get_property(_subdir_tests DIRECTORY ${subdir} PROPERTY TESTS)
        foreach(_test IN LISTS _subdir_tests)
            set(_home "${KLOG_TEST_HOME_ROOT}/${_test}")
            set_property(TEST ${_test} DIRECTORY ${subdir} APPEND PROPERTY
                ENVIRONMENT_MODIFICATION
                    "HOME=set:${_home}"
                    "USERPROFILE=set:${_home}"
                    "XDG_CONFIG_HOME=set:${_home}/.config"
                    "XDG_DATA_HOME=set:${_home}/.local/share"
                    "XDG_CACHE_HOME=set:${_home}/.cache")
            set_property(TEST ${_test} DIRECTORY ${subdir} APPEND PROPERTY
                FIXTURES_REQUIRED klog_test_home)
            list(APPEND _klog_isolated_tests ${_test})
        endforeach()
    endforeach()

    list(JOIN _klog_isolated_tests "," _klog_isolated_tests_csv)
    add_test(NAME klog_reset_test_homes
        COMMAND ${CMAKE_COMMAND}
            "-DROOT=${KLOG_TEST_HOME_ROOT}"
            "-DTESTS=${_klog_isolated_tests_csv}"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/ResetTestHomes.cmake")
    set_tests_properties(klog_reset_test_homes PROPERTIES FIXTURES_SETUP klog_test_home)
endif()
