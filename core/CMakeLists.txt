add_library(QotikCore INTERFACE)
add_library(Qotik::Core ALIAS QotikCore)

target_include_directories(QotikCore INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_features(QotikCore INTERFACE cxx_std_11)

if(BUILD_TESTING AND CMAKE_SOURCE_DIR STREQUAL PROJECT_SOURCE_DIR)
    foreach(name IN ITEMS ClassMacros Foundations Signal)
        add_executable(${name}Test tests/${name}Test.cpp)
        target_link_libraries(${name}Test PRIVATE Qotik::Core)
        set_target_properties(${name}Test PROPERTIES
            CXX_STANDARD 11
            CXX_STANDARD_REQUIRED ON
            CXX_EXTENSIONS OFF
        )
        add_test(NAME core.${name} COMMAND ${name}Test)
        set_tests_properties(core.${name} PROPERTIES TIMEOUT 15)
    endforeach()
endif()
