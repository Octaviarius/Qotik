cmake_minimum_required(VERSION 3.14)
set(versionHeader "${CMAKE_CURRENT_SOURCE_DIR}/core/include/qotik/core/Version.h")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${versionHeader}")
foreach(part MAJOR MINOR PATCH)
    file(STRINGS "${versionHeader}" definition REGEX "^#define[ \t]+QOTIK_VERSION_${part}[ \t]+[0-9]+$")
    if(NOT definition MATCHES "^#define[ \t]+QOTIK_VERSION_${part}[ \t]+([0-9]+)$" OR CMAKE_MATCH_1 GREATER 255)
        message(FATAL_ERROR "Invalid QOTIK_VERSION_${part} in Version.h")
    endif()
    set(version${part} "${CMAKE_MATCH_1}")
endforeach()

project(Qotik VERSION "${versionMAJOR}.${versionMINOR}.${versionPATCH}" LANGUAGES CXX)

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

if(CMAKE_SOURCE_DIR STREQUAL PROJECT_SOURCE_DIR)
    include(CTest)
    option(BUILD_SHARED_LIBS "Build Qotik as a shared library" OFF)
endif()

option(QOTIK_SPLIT_DEBUG_SYMBOLS "Separate symbols in Release and MinSizeRel binaries" ON)
include(cmake/QotikSymbols.cmake)
add_subdirectory(core)
option(QOTIK_BUILD_GUI "Build the Gui module" ON)
if(QOTIK_BUILD_GUI)
    add_subdirectory(gui)
    if(WIN32)
        option(QOTIK_BUILD_WIDGETS "Build the Widgets module" ON)
        if(QOTIK_BUILD_WIDGETS)
            add_subdirectory(widgets)
        endif()
    endif()
endif()

if(CMAKE_SOURCE_DIR STREQUAL PROJECT_SOURCE_DIR)
    install(FILES LICENSE DESTINATION "${CMAKE_INSTALL_DATADIR}/licenses/Qotik")
    set(packageDir "${CMAKE_INSTALL_LIBDIR}/cmake/Qotik")
    configure_package_config_file(cmake/QotikConfig.cmake.in
        "${CMAKE_CURRENT_BINARY_DIR}/QotikConfig.cmake"
        INSTALL_DESTINATION "${packageDir}")
    write_basic_package_version_file("${CMAKE_CURRENT_BINARY_DIR}/QotikConfigVersion.cmake"
        VERSION "${PROJECT_VERSION}" COMPATIBILITY SameMinorVersion)
    install(EXPORT QotikTargets NAMESPACE Qotik:: DESTINATION "${packageDir}")
    install(FILES cmake/QotikSymbols.cmake cmake/SplitSymbols.cmake
                  "${CMAKE_CURRENT_BINARY_DIR}/QotikConfig.cmake"
                  "${CMAKE_CURRENT_BINARY_DIR}/QotikConfigVersion.cmake"
            DESTINATION "${packageDir}")

    add_subdirectory(examples)
    find_program(QOTIK_CLANG_FORMAT NAMES clang-format)
    if(QOTIK_CLANG_FORMAT)
        file(GLOB_RECURSE formatFiles CONFIGURE_DEPENDS
            "core/*.h" "core/*.cpp" "gui/*.h" "gui/*.cpp" "widgets/*.h" "widgets/*.cpp" "examples/*.cpp")
        add_custom_target(check-format
            COMMAND "${QOTIK_CLANG_FORMAT}" --style=file --dry-run --Werror ${formatFiles}
            COMMAND "${CMAKE_COMMAND}" "-Dfiles=${formatFiles}" -P "${PROJECT_SOURCE_DIR}/cmake/CheckSpacing.cmake"
            VERBATIM)
    endif()

    if(BUILD_TESTING AND CMAKE_VERSION VERSION_GREATER_EQUAL 3.15)
        add_test(NAME package.Consumer
            COMMAND "${CMAKE_COMMAND}"
                "-Dsource=${PROJECT_SOURCE_DIR}"
                "-Dbinary=${PROJECT_BINARY_DIR}"
                "-Dgenerator=${CMAKE_GENERATOR}"
                "-Dplatform=${CMAKE_GENERATOR_PLATFORM}"
                "-Dtoolset=${CMAKE_GENERATOR_TOOLSET}"
                "-Dcompiler=${CMAKE_CXX_COMPILER}"
                "-Dconfig=$<CONFIG>"
                "-DsplitSymbols=${QOTIK_SPLIT_DEBUG_SYMBOLS}"
                "-Dcoroutines=${QOTIK_TEST_COROUTINES}"
                "-DpackageDir=${packageDir}"
                "-DbinDir=${CMAKE_INSTALL_BINDIR}"
                -P "${PROJECT_SOURCE_DIR}/cmake/CheckPackage.cmake")
        set_tests_properties(package.Consumer PROPERTIES TIMEOUT 120)
    endif()
endif()
