cmake_minimum_required(VERSION 3.14)
project(Qotik VERSION 0.1.0 LANGUAGES CXX)

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

if(CMAKE_SOURCE_DIR STREQUAL PROJECT_SOURCE_DIR)
    include(CTest)
    option(BUILD_SHARED_LIBS "Build Qotik as a shared library" OFF)
endif()

add_subdirectory(core)

if(CMAKE_SOURCE_DIR STREQUAL PROJECT_SOURCE_DIR)
    set(packageDir "${CMAKE_INSTALL_LIBDIR}/cmake/Qotik")
    configure_package_config_file(cmake/QotikConfig.cmake.in
        "${CMAKE_CURRENT_BINARY_DIR}/QotikConfig.cmake"
        INSTALL_DESTINATION "${packageDir}")
    write_basic_package_version_file("${CMAKE_CURRENT_BINARY_DIR}/QotikConfigVersion.cmake"
        VERSION "${PROJECT_VERSION}" COMPATIBILITY SameMinorVersion)
    install(EXPORT QotikTargets NAMESPACE Qotik:: DESTINATION "${packageDir}")
    install(FILES "${CMAKE_CURRENT_BINARY_DIR}/QotikConfig.cmake"
                  "${CMAKE_CURRENT_BINARY_DIR}/QotikConfigVersion.cmake"
            DESTINATION "${packageDir}")

    add_subdirectory(examples)
    find_program(QOTIK_CLANG_FORMAT NAMES clang-format)
    if(QOTIK_CLANG_FORMAT)
        file(GLOB_RECURSE formatFiles CONFIGURE_DEPENDS
            "core/*.h" "core/*.cpp" "examples/*.cpp")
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
                "-Dcoroutines=${QOTIK_TEST_COROUTINES}"
                "-DpackageDir=${packageDir}"
                "-DbinDir=${CMAKE_INSTALL_BINDIR}"
                -P "${PROJECT_SOURCE_DIR}/cmake/CheckPackage.cmake")
        set_tests_properties(package.Consumer PROPERTIES TIMEOUT 120)
    endif()
endif()
