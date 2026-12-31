add_library(QotikGui src/Gui.cpp)
add_library(Qotik::Gui ALIAS QotikGui)
target_link_libraries(QotikGui PUBLIC Qotik::Core)
target_include_directories(QotikGui PUBLIC
    "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>"
    "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>")
set_target_properties(QotikGui PROPERTIES EXPORT_NAME Gui CXX_STANDARD 11 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS OFF)
if(WIN32)
    target_sources(QotikGui PRIVATE
        src/windows/FileDialog.cpp
        src/windows/Clipboard.cpp
        src/windows/Backdrop.cpp
        src/windows/Shadow.cpp
        src/windows/Box.cpp
        src/Icon.cpp
        src/Shape.cpp
        src/windows/Image.cpp
        src/windows/Dispatcher.cpp
        src/windows/Font.cpp
        src/windows/Painter.cpp
        src/windows/PainterPath.cpp
        src/windows/PaintTarget.cpp
        src/windows/Window.cpp)
    target_link_libraries(QotikGui PRIVATE user32 imm32 d2d1 dwrite windowscodecs ole32 runtimeobject)
    target_compile_definitions(QotikGui PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
endif()

if(BUILD_SHARED_LIBS)
    target_compile_definitions(QotikGui PRIVATE QOTIK_BUILD_GUI_LIBRARY)
    set_target_properties(QotikGui PROPERTIES VERSION "${PROJECT_VERSION}" SOVERSION "${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}")
endif()
qotik_split_debug_symbols(QotikGui)

if(CMAKE_SOURCE_DIR STREQUAL PROJECT_SOURCE_DIR)
    install(TARGETS QotikGui EXPORT QotikTargets
        ARCHIVE DESTINATION "${CMAKE_INSTALL_LIBDIR}"
        LIBRARY DESTINATION "${CMAKE_INSTALL_LIBDIR}"
        RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}")
    install(DIRECTORY include/ DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}")
endif()

if(BUILD_TESTING AND CMAKE_SOURCE_DIR STREQUAL PROJECT_SOURCE_DIR)
    set(portableTests Paint Color Geometry Module)
    set(windowsTests BrushCache Upload TextCache StrokeCache InputMethod TextLayout FileDialog Modal Clipboard Backdrop BackdropRegions Icon ImageFill Shadow Bevel Edges Layers Box PathClip Shape Offscreen Cursor Dpi Gradient Transform Image InnerStroke PaintTarget Font Path Painter Repaint Events Window Dispatcher)
    if(WIN32)
        list(APPEND portableTests ${windowsTests})
    endif()
    foreach(name IN LISTS portableTests)
        add_executable(Gui${name}Test tests/${name}Test.cpp)
        target_link_libraries(Gui${name}Test PRIVATE Qotik::Gui)
        set_target_properties(Gui${name}Test PROPERTIES CXX_STANDARD 11 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS OFF)
        add_test(NAME gui.${name} COMMAND Gui${name}Test)
        set_tests_properties(gui.${name} PROPERTIES TIMEOUT 15)
        if(WIN32 AND BUILD_SHARED_LIBS)
            set_tests_properties(gui.${name} PROPERTIES WORKING_DIRECTORY "$<TARGET_FILE_DIR:QotikCore>")
        endif()
    endforeach()
    if(WIN32)
        target_link_libraries(GuiInnerStrokeTest PRIVATE d2d1)
        target_compile_definitions(GuiInnerStrokeTest PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
    endif()
endif()
