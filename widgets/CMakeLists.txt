add_library(QotikWidgets src/CheckBox.cpp src/Button.cpp src/Pressable.cpp src/Label.cpp src/Style.cpp src/WidgetWindow.cpp src/Widget.cpp src/Widgets.cpp)
add_library(Qotik::Widgets ALIAS QotikWidgets)
target_link_libraries(QotikWidgets PUBLIC Qotik::Gui)
target_include_directories(QotikWidgets PUBLIC
    "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>"
    "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>")
set_target_properties(QotikWidgets PROPERTIES EXPORT_NAME Widgets CXX_STANDARD 11 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS OFF)
if(BUILD_SHARED_LIBS)
    target_compile_definitions(QotikWidgets PRIVATE QOTIK_BUILD_WIDGETS_LIBRARY)
    set_target_properties(QotikWidgets PROPERTIES VERSION "${PROJECT_VERSION}" SOVERSION "${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}")
endif()
qotik_split_debug_symbols(QotikWidgets)

if(CMAKE_SOURCE_DIR STREQUAL PROJECT_SOURCE_DIR)
    install(TARGETS QotikWidgets EXPORT QotikTargets
        ARCHIVE DESTINATION "${CMAKE_INSTALL_LIBDIR}"
        LIBRARY DESTINATION "${CMAKE_INSTALL_LIBDIR}"
        RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}")
    install(DIRECTORY include/ DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}")
endif()

if(BUILD_TESTING AND CMAKE_SOURCE_DIR STREQUAL PROJECT_SOURCE_DIR)
    foreach(name IN ITEMS CheckBox Button Pressable Label Primitives Outline Metrics Style Palette Keyboard Focus Capture Input Picking Damage Clip Render Host State Bounds Tree Module)
        add_executable(Widgets${name}Test tests/${name}Test.cpp)
        target_link_libraries(Widgets${name}Test PRIVATE Qotik::Widgets)
        set_target_properties(Widgets${name}Test PROPERTIES CXX_STANDARD 11 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS OFF)
        add_test(NAME widgets.${name} COMMAND Widgets${name}Test)
        set_tests_properties(widgets.${name} PROPERTIES TIMEOUT 15)
        if(BUILD_SHARED_LIBS)
            add_custom_command(TARGET Widgets${name}Test POST_BUILD
                COMMAND "${CMAKE_COMMAND}" -E copy_if_different
                    "$<TARGET_FILE:QotikCore>" "$<TARGET_FILE:QotikGui>" "$<TARGET_FILE_DIR:QotikWidgets>")
        endif()
    endforeach()
endif()
