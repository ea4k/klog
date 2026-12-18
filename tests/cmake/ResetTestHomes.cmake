# Recreates an empty HOME for each test at the start of every ctest run.
# Called by the klog_reset_test_homes fixture defined in tests/CMakeLists.txt.
#
# Usage: cmake -DROOT=<dir> -DTESTS=<name1,name2,...> -P ResetTestHomes.cmake

if(NOT ROOT OR NOT TESTS)
    message(FATAL_ERROR "ROOT and TESTS must be set")
endif()

file(REMOVE_RECURSE "${ROOT}")

string(REPLACE "," ";" _tests "${TESTS}")
foreach(_test IN LISTS _tests)
    # KLog keeps its files in $HOME/.klog (Linux, macOS) or %USERPROFILE%\klog (Windows).
    file(MAKE_DIRECTORY "${ROOT}/${_test}/.klog" "${ROOT}/${_test}/klog")
endforeach()
