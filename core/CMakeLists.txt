add_library(QotikCore INTERFACE)
add_library(Qotik::Core ALIAS QotikCore)

target_include_directories(QotikCore INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_features(QotikCore INTERFACE cxx_std_11)

if(BUILD_TESTING AND CMAKE_SOURCE_DIR STREQUAL PROJECT_SOURCE_DIR)
    add_executable(ClassMacrosTest tests/ClassMacrosTest.cpp)
    target_link_libraries(ClassMacrosTest PRIVATE Qotik::Core)
    set_target_properties(ClassMacrosTest PROPERTIES
        CXX_STANDARD 11
        CXX_STANDARD_REQUIRED ON
        CXX_EXTENSIONS OFF
    )
    add_test(NAME core.ClassMacros COMMAND ClassMacrosTest)
endif()
