find_package(Threads REQUIRED)
add_library(QotikCore src/Application.cpp src/EventLoop.cpp src/Object.cpp src/Thread.cpp src/ThreadPool.cpp src/Timer.cpp)
add_library(Qotik::Core ALIAS QotikCore)

option(QOTIK_ENABLE_LOGGING "Build stream diagnostics and message handlers" ON)
if(QOTIK_ENABLE_LOGGING)
    target_sources(QotikCore PRIVATE src/Logging.cpp)
else()
    target_compile_definitions(QotikCore PUBLIC QOTIK_NO_LOGGING)
endif()

target_include_directories(QotikCore PUBLIC
    "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>"
    "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>")
target_compile_features(QotikCore PUBLIC cxx_std_11)
target_link_libraries(QotikCore PUBLIC Threads::Threads)
set_target_properties(QotikCore PROPERTIES CXX_STANDARD 11 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS OFF)

set_target_properties(QotikCore PROPERTIES EXPORT_NAME Core)
if(BUILD_SHARED_LIBS)
    set_target_properties(QotikCore PROPERTIES VERSION "${PROJECT_VERSION}" SOVERSION "${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}")
    target_compile_definitions(QotikCore PUBLIC QOTIK_SHARED PRIVATE QOTIK_BUILD_CORE)
endif()

if(CMAKE_SOURCE_DIR STREQUAL PROJECT_SOURCE_DIR)
    install(TARGETS QotikCore EXPORT QotikTargets
        ARCHIVE DESTINATION "${CMAKE_INSTALL_LIBDIR}"
        LIBRARY DESTINATION "${CMAKE_INSTALL_LIBDIR}"
        RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}")
    install(DIRECTORY include/ DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}")
endif()

if(BUILD_TESTING AND CMAKE_SOURCE_DIR STREQUAL PROJECT_SOURCE_DIR)
    set(QOTIK_TEST_STANDARD 11 CACHE STRING "C++ standard for test consumers")
    if(NOT QOTIK_TEST_STANDARD MATCHES "^(11|14|17|20|23)$")
        message(FATAL_ERROR "Unsupported QOTIK_TEST_STANDARD")
    endif()

    option(QOTIK_COMPARE_QT "Build the optional Qt 6 signal comparison" OFF)
    if(QOTIK_COMPARE_QT)
        find_package(Qt6 REQUIRED COMPONENTS Core)
        add_executable(Comparison EXCLUDE_FROM_ALL benchmarks/Comparison.cpp)
        target_compile_definitions(Comparison PRIVATE QT_NO_KEYWORDS)
        target_link_libraries(Comparison PRIVATE Qotik::Core Qt6::Core)
        set_target_properties(Comparison PROPERTIES AUTOMOC ON CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS OFF)
    endif()

    # Probe the consumer language mode independently of the C++11 library.
    if("cxx_std_20" IN_LIST CMAKE_CXX_COMPILE_FEATURES)
        function(checkCoroutines)
            include(CheckCXXSourceCompiles)
            set(CMAKE_CXX_STANDARD 20)
            set(CMAKE_CXX_STANDARD_REQUIRED ON)
            set(CMAKE_REQUIRED_INCLUDES "${CMAKE_CURRENT_SOURCE_DIR}/include")
            check_cxx_source_compiles("
                #include <qotik/core/Compiler.h>
                #if !QOTIK_HAS_COROUTINES
                #error Missing coroutine support
                #endif
                #include <coroutine>
                int main() { return 0; }
            " QOTIK_TEST_COROUTINES)
        endfunction()
        checkCoroutines()
    endif()

    if(QOTIK_TEST_STANDARD GREATER_EQUAL 20 AND NOT QOTIK_TEST_COROUTINES)
        message(FATAL_ERROR "The requested consumer test requires coroutine support")
    endif()

    if(QOTIK_TEST_COROUTINES)
        set(taskStandard 20)
        if(QOTIK_TEST_STANDARD GREATER 20)
            set(taskStandard ${QOTIK_TEST_STANDARD})
        endif()
        add_executable(TaskTest tests/TaskTest.cpp)
        target_link_libraries(TaskTest PRIVATE Qotik::Core)
        set_target_properties(TaskTest PROPERTIES CXX_STANDARD ${taskStandard} CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS OFF)
        add_test(NAME core.Task COMMAND TaskTest)
        set_tests_properties(core.Task PROPERTIES TIMEOUT 30)
    endif()

    add_executable(MigrationStress tests/MigrationStress.cpp)
    target_link_libraries(MigrationStress PRIVATE Qotik::Core)
    set_target_properties(MigrationStress PROPERTIES CXX_STANDARD ${QOTIK_TEST_STANDARD} CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS OFF)
    add_test(NAME core.MigrationStress COMMAND MigrationStress)
    set_tests_properties(core.MigrationStress PROPERTIES TIMEOUT 60)

    if(NOT BUILD_SHARED_LIBS)
        if(QOTIK_TEST_COROUTINES)
            add_executable(TaskBenchmark EXCLUDE_FROM_ALL benchmarks/TaskBenchmark.cpp)
            target_link_libraries(TaskBenchmark PRIVATE Qotik::Core)
            set_target_properties(TaskBenchmark PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS OFF)
        endif()

        foreach(name IN ITEMS QueueBenchmark MemoryBenchmark)
            add_executable(${name} EXCLUDE_FROM_ALL benchmarks/${name}.cpp)
            target_link_libraries(${name} PRIVATE Qotik::Core)
            set_target_properties(${name} PROPERTIES CXX_STANDARD 11 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS OFF)
        endforeach()
    endif()

    add_executable(SignalBenchmark EXCLUDE_FROM_ALL benchmarks/SignalBenchmark.cpp)
    target_link_libraries(SignalBenchmark PRIVATE Qotik::Core)
    set_target_properties(SignalBenchmark PROPERTIES CXX_STANDARD 11 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS OFF)

    foreach(name IN ITEMS ClassMacros Object ThreadPool Schedule Queue Migration Logging Dispatch Timeout Context Subscription Clock Scope Foundations Signal Delivery Timer Module)
        add_executable(${name}Test tests/${name}Test.cpp)
        target_link_libraries(${name}Test PRIVATE Qotik::Core)
        set_target_properties(${name}Test PROPERTIES
            CXX_STANDARD ${QOTIK_TEST_STANDARD}
            CXX_STANDARD_REQUIRED ON
            CXX_EXTENSIONS OFF
        )
        add_test(NAME core.${name} COMMAND ${name}Test)
        set_tests_properties(core.${name} PROPERTIES TIMEOUT 15)
    endforeach()

    # The only reference into this library comes from QOTIK_DECLARE_MODULE.
    add_library(ModuleProvider tests/modules/Provider.cpp)
    target_link_libraries(ModuleProvider PUBLIC Qotik::Core)
    set_target_properties(ModuleProvider PROPERTIES CXX_STANDARD 11 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS OFF)
    target_sources(ModuleTest PRIVATE tests/modules/Root.cpp)
    target_link_libraries(ModuleTest PRIVATE ModuleProvider)

    target_compile_definitions(FoundationsTest PRIVATE
        EXPECTED_MAJOR=${PROJECT_VERSION_MAJOR} EXPECTED_MINOR=${PROJECT_VERSION_MINOR}
        EXPECTED_PATCH=${PROJECT_VERSION_PATCH} EXPECTED_VERSION="${PROJECT_VERSION}")
endif()

get_property(coreTargets DIRECTORY PROPERTY BUILDSYSTEM_TARGETS)
foreach(target IN LISTS coreTargets)
    qotik_split_debug_symbols("${target}")
endforeach()

if(BUILD_TESTING AND CMAKE_SOURCE_DIR STREQUAL PROJECT_SOURCE_DIR)
    if(CMAKE_CONFIGURATION_TYPES)
        set(symbolConfigs CONFIGURATIONS Release MinSizeRel)
    endif()

    foreach(target IN ITEMS TimerTest QotikCore)
        get_target_property(symbols "${target}" QOTIK_DEBUG_FILE)
        if(symbols)
            add_test(NAME symbols.${target} COMMAND "${CMAKE_COMMAND}"
                "-Dbinary=$<TARGET_FILE:${target}>" "-Dsymbols=${symbols}"
                "-Dobjdump=${CMAKE_OBJDUMP}" -P "${PROJECT_SOURCE_DIR}/cmake/CheckSymbols.cmake"
                ${symbolConfigs})
        endif()
    endforeach()
endif()
