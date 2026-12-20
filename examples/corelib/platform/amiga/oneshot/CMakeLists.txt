cmake_minimum_required(VERSION 3.21)
project(dispatchertest LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Same single-RPATH approach as the Qt build: no automatic entries,
# one explicit entry that the AmigaOS4 loader understands.
set(CMAKE_SKIP_RPATH ON)
set(TEST_RPATH "" CACHE STRING "Single RPATH entry for the executables (leave empty for none)")

function(test_one_rpath target)
    if(TEST_RPATH)
        target_link_options(${target} PRIVATE
            "-Wl,--disable-new-dtags"
            "-Wl,-rpath,${TEST_RPATH}")
    endif()
endfunction()

# --- Step 2: libc primitives, no Qt involved ---
add_executable(libctest libctest.c)
test_one_rpath(libctest)

# --- Step 1: QCoreApplication event loop test ---
find_package(Qt6 COMPONENTS Core QUIET)
if(Qt6_FOUND)
    add_executable(coretest coretest.cpp)
    target_link_libraries(coretest PRIVATE Qt6::Core)
    test_one_rpath(coretest)

    # Qt's CMake config can add its own link directories; make sure the
    # library directory is still known to the linker at link time.
    if(TEST_RPATH_LINK)
        target_link_options(coretest PRIVATE "-Wl,-rpath-link,${TEST_RPATH_LINK}")
    endif()
else()
    message(WARNING "Qt6 Core not found: only libctest will be built "
                    "(set Qt6_DIR or CMAKE_PREFIX_PATH)")
endif()

set(QT_NO_PRIVATE_MODULE_WARNING ON)
set(QT_SKIP_AUTO_PLUGIN_INCLUSION ON)   # applies to static plugin linking

find_package(Qt6 COMPONENTS Gui QUIET)
if(Qt6_FOUND AND TARGET Qt6::Gui)
    add_executable(guitest guitest.cpp)
    target_link_libraries(guitest PRIVATE Qt6::Gui)
    test_one_rpath(guitest)
endif()

find_package(Qt6 COMPONENTS Gui OpenGL QUIET)
add_executable(gltest gltest.cpp)
target_link_libraries(gltest PRIVATE Qt6::Gui Qt6::OpenGL)
test_one_rpath(gltest)

find_package(Qt6 COMPONENTS Widgets REQUIRED)
add_executable(widgettest widgettest.cpp)
target_link_libraries(widgettest PRIVATE Qt6::Widgets)
test_one_rpath(widgettest)

add_executable(envtest envtest.c)
test_one_rpath(envtest)