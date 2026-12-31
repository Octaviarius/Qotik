cmake_minimum_required(VERSION 3.14)

function(addGuiExample)
    add_executable(GuiExample WIN32 GuiExample.cpp)
    target_link_libraries(GuiExample PRIVATE Qotik::Gui)
    set_target_properties(GuiExample PROPERTIES CXX_STANDARD 11 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS OFF)
    if(MSVC)
        target_link_options(GuiExample PRIVATE /ENTRY:mainCRTStartup)
    endif()
    get_target_property(guiType Qotik::Gui TYPE)
    if(guiType STREQUAL "SHARED_LIBRARY")
        add_custom_command(TARGET GuiExample POST_BUILD
            COMMAND "${CMAKE_COMMAND}" -E copy_if_different "$<TARGET_FILE:Qotik::Core>" "$<TARGET_FILE_DIR:GuiExample>"
            COMMAND "${CMAKE_COMMAND}" -E copy_if_different "$<TARGET_FILE:Qotik::Gui>" "$<TARGET_FILE_DIR:GuiExample>")
    endif()
    add_test(NAME gui.Example COMMAND GuiExample --smoke)
    set_tests_properties(gui.Example PROPERTIES TIMEOUT 10)

    if(TARGET Qotik::Widgets)
        foreach(sample IN ITEMS WidgetsExample ControlsExample)
            add_executable(${sample} WIN32 ${sample}.cpp)
            target_link_libraries(${sample} PRIVATE Qotik::Widgets)
            set_target_properties(${sample} PROPERTIES CXX_STANDARD 11 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS OFF)
            if(MSVC)
                target_link_options(${sample} PRIVATE /ENTRY:mainCRTStartup)
            endif()
            if(guiType STREQUAL "SHARED_LIBRARY")
                add_custom_command(TARGET ${sample} POST_BUILD
                    COMMAND "${CMAKE_COMMAND}" -E copy_if_different
                        "$<TARGET_FILE:Qotik::Core>" "$<TARGET_FILE:Qotik::Gui>" "$<TARGET_FILE:Qotik::Widgets>"
                        "$<TARGET_FILE_DIR:${sample}>")
            endif()
        endforeach()
        add_test(NAME widgets.Example COMMAND WidgetsExample --smoke)
        add_test(NAME widgets.Controls COMMAND ControlsExample --smoke)
        add_test(NAME widgets.Gallery COMMAND ControlsExample --verify)
        set_tests_properties(widgets.Gallery PROPERTIES TIMEOUT 90)
        set_tests_properties(widgets.Example widgets.Controls PROPERTIES TIMEOUT 10)
    endif()
endfunction()

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(QotikExample LANGUAGES CXX)
    find_package(Qotik 0.2 CONFIG REQUIRED COMPONENTS Core OPTIONAL_COMPONENTS Gui Widgets)
    enable_testing()
    if(WIN32 AND TARGET Qotik::Gui)
        addGuiExample()
    endif()
    add_executable(TimerExample TimerExample.cpp)
    target_link_libraries(TimerExample PRIVATE Qotik::Core)
    set_target_properties(TimerExample PROPERTIES CXX_STANDARD 11 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS OFF)
    qotik_split_debug_symbols(TimerExample)
    add_test(NAME TimerExample COMMAND TimerExample)
    set_tests_properties(TimerExample PROPERTIES TIMEOUT 10)
    if(QOTIK_TEST_COROUTINES)
        add_executable(TaskExample TaskExample.cpp)
        target_link_libraries(TaskExample PRIVATE Qotik::Core)
        set_target_properties(TaskExample PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS OFF)
        qotik_split_debug_symbols(TaskExample)
        add_test(NAME TaskExample COMMAND TaskExample)
        set_tests_properties(TaskExample PROPERTIES TIMEOUT 10 PASS_REGULAR_EXPRESSION "42")
    endif()

    return()
endif()

if(WIN32 AND TARGET Qotik::Gui)
    addGuiExample()
endif()

set(QOTIK_SIZE_LIMIT 0 CACHE STRING "Maximum TimerExample executable size in bytes (0 disables the limit)")
set(QOTIK_LIBRARY_LIMIT 0 CACHE STRING "Maximum library size in bytes (0 disables the limit)")
add_executable(Baseline EXCLUDE_FROM_ALL Baseline.cpp)
add_executable(TimerExample EXCLUDE_FROM_ALL TimerExample.cpp)
target_link_libraries(TimerExample PRIVATE Qotik::Core)
foreach(example IN ITEMS Baseline TimerExample)
    set_target_properties(${example} PROPERTIES CXX_STANDARD 11 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS OFF)
    qotik_split_debug_symbols(${example})
    if(MINGW AND NOT BUILD_SHARED_LIBS)
        target_link_options(${example} PRIVATE -static)
    endif()
    if(MINGW)
        target_link_options(${example} PRIVATE "$<$<CONFIG:MinSizeRel>:-Wl,--gc-sections>")
    endif()
endforeach()

get_target_property(sizeFile QotikCore QOTIK_SIZE_FILE)
if(NOT sizeFile)
    set(sizeFile "$<TARGET_FILE:QotikCore>")
endif()

add_custom_target(check-size
    COMMAND "${CMAKE_COMMAND}"
        "-Dbaseline=$<TARGET_FILE:Baseline>"
        "-Dexample=$<TARGET_FILE:TimerExample>"
        "-Dlibrary=${sizeFile}"
        "-DlibraryLimit=${QOTIK_LIBRARY_LIMIT}"
        "-Dlimit=${QOTIK_SIZE_LIMIT}"
        -P "${PROJECT_SOURCE_DIR}/cmake/CheckSize.cmake"
    DEPENDS Baseline TimerExample
    VERBATIM)
