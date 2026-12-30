# Build the example in a separate project against only the installed package.
function(run)
    execute_process(COMMAND ${ARGV} RESULT_VARIABLE status)
    if(NOT status STREQUAL "0")
        message(FATAL_ERROR "Command failed (${status}): ${ARGV}")
    endif()
endfunction()

set(prefix "${binary}/package/${config}")
set(consumer "${binary}/consumer/${config}")
set(options)
if(config)
    list(APPEND options --config "${config}")
endif()
set(generatorOptions -G "${generator}")
if(platform)
    list(APPEND generatorOptions -A "${platform}")
endif()
if(toolset)
    list(APPEND generatorOptions -T "${toolset}")
endif()

run("${CMAKE_COMMAND}" --install "${binary}" --prefix "${prefix}" ${options})
run("${CMAKE_COMMAND}" -S "${source}/examples" -B "${consumer}" ${generatorOptions}
    "-DCMAKE_CXX_COMPILER=${compiler}" "-DCMAKE_BUILD_TYPE=${config}"
    "-DQOTIK_SPLIT_DEBUG_SYMBOLS=${splitSymbols}"
    "-DQOTIK_TEST_COROUTINES=${coroutines}"
    "-DQotik_DIR=${prefix}/${packageDir}")
run("${CMAKE_COMMAND}" --build "${consumer}" ${options})
if(WIN32)
    set(ENV{PATH} "${prefix}/${binDir};$ENV{PATH}")
endif()
execute_process(COMMAND "${CMAKE_CTEST_COMMAND}" -C "${config}" --output-on-failure
    WORKING_DIRECTORY "${consumer}" RESULT_VARIABLE status)
if(NOT status STREQUAL "0")
    message(FATAL_ERROR "Installed example failed")
endif()
