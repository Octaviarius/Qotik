add_library(QotikWidgets
    src/TextEdit.cpp
    src/TextModel.cpp
    src/StatusBar.cpp
    src/Menu.cpp
    src/TabBar.cpp
    src/Splitter.cpp
    src/FormLayout.cpp
    src/Popup.cpp
    src/CommonStyle.cpp
    src/TreeView.cpp
    src/TableView.cpp
    src/ListView.cpp
    src/ItemDelegate.cpp
    src/ItemView.cpp
    src/StringModel.cpp
    src/ComboBox.cpp
    src/LineEdit.cpp
    src/ScrollArea.cpp
    src/ScrollBar.cpp
    src/Slider.cpp
    src/ProgressBar.cpp
    src/RangeWidget.cpp
    src/Frame.cpp
    src/RadioButton.cpp
    src/GridLayout.cpp
    src/BoxLayout.cpp
    src/Layout.cpp
    src/BuiltInStyles.cpp
    src/Button.cpp
    src/CheckBox.cpp
    src/Switch.cpp
    src/Label.cpp
    src/Pressable.cpp
    src/Style.cpp
    src/StyleRegistry.cpp
    src/Widget.cpp
    src/Widgets.cpp
    src/WidgetWindow.cpp)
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
    if(BUILD_SHARED_LIBS)
        add_custom_command(TARGET QotikWidgets POST_BUILD
            COMMAND "${CMAKE_COMMAND}" -E copy_if_different
                "$<TARGET_FILE:QotikCore>" "$<TARGET_FILE:QotikGui>" "$<TARGET_FILE_DIR:QotikWidgets>")
    endif()

    foreach(name IN ITEMS
            RasterTiles
            SizeHint
            Toggle
            TextEdit
            InputMask
            Validator
            LineInput
            TextClip
            TextSelect
            Undo
            TextModel
            TextCursor
            InputDialog
            MessageBox
            DialogButtonBox
            Dialog
            MainWindow
            StatusBar
            ToolBar
            ToolButton
            ButtonMenu
            Switch
            SpinBox
            MenuBar
            Menu
            Separator
            ScrollFit
            TabWidget
            TabBar
            Splitter
            StackedWidget
            StackLayout
            FormLayout
            GroupBox
            Context
            ToolTip
            Popup
            Mnemonic
            ActionGroup
            Action
            Shortcut
            Theme
            Icon
            VisualBounds
            Inheritance
            StyleOption
            TreeView
            TableView
            ListView
            Delegate
            Selection
            ItemView
            ViewModel
            ItemModel
            ComboBox
            ComboModel
            LineEdit
            Scroll
            Slider
            ProgressBar
            Frame
            RadioButton
            GridLayout
            Spacer
            BoxLayout
            Layout
            SizePolicy
            Module Tree Bounds State Host Render Clip Damage Picking Input Capture Focus Keyboard
            Palette Style StyleRegistry Metrics Outline Primitives Label Pressable Button CheckBox)
        add_executable(Widgets${name}Test tests/${name}Test.cpp)
        target_link_libraries(Widgets${name}Test PRIVATE Qotik::Widgets)
        set_target_properties(Widgets${name}Test PROPERTIES CXX_STANDARD 11 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS OFF)
        add_test(NAME widgets.${name} COMMAND Widgets${name}Test)
        set_tests_properties(widgets.${name} PROPERTIES TIMEOUT 15)
    endforeach()
endif()
