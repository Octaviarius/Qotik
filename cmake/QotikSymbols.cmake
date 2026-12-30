# Only targets owned by this project opt in automatically. Consumers can use
# the same function for their final executable after find_package(Qotik).
set_property(GLOBAL PROPERTY QOTIK_SYMBOL_SCRIPT "${CMAKE_CURRENT_LIST_DIR}/SplitSymbols.cmake")

function(qotik_split_debug_symbols target)
    if(DEFINED QOTIK_SPLIT_DEBUG_SYMBOLS AND NOT QOTIK_SPLIT_DEBUG_SYMBOLS)
        return()
    endif()

    string(TOLOWER "${CMAKE_BUILD_TYPE}" config)
    if(NOT CMAKE_CONFIGURATION_TYPES AND NOT config MATCHES "^(release|minsizerel)$")
        return()
    endif()

    get_target_property(kind "${target}" TYPE)
    if(NOT kind MATCHES "^(EXECUTABLE|SHARED_LIBRARY|STATIC_LIBRARY|MODULE_LIBRARY)$")
        return()
    endif()

    set(enabled "$<OR:$<CONFIG:Release>,$<CONFIG:MinSizeRel>>")
    if(MSVC)
        # Embed CodeView in objects so static consumers need no compiler PDB.
        target_compile_options("${target}" PRIVATE "$<${enabled}:/Z7>")
        if(NOT kind STREQUAL "STATIC_LIBRARY")
            set_property(TARGET "${target}" PROPERTY QOTIK_DEBUG_FILE "$<TARGET_PDB_FILE:${target}>")
            target_link_options("${target}" PRIVATE
                "$<${enabled}:/DEBUG:FULL;/OPT:REF;/OPT:ICF;/INCREMENTAL:NO>")
        endif()
        return()
    endif()

    if(APPLE)
        find_program(QOTIK_DSYMUTIL dsymutil)
        if(NOT QOTIK_DSYMUTIL OR NOT CMAKE_STRIP)
            message(FATAL_ERROR "Qotik needs dsymutil and strip to separate Apple debug symbols")
        endif()
    elseif(NOT CMAKE_OBJCOPY)
        message(FATAL_ERROR "Set CMAKE_OBJCOPY or disable QOTIK_SPLIT_DEBUG_SYMBOLS")
    endif()

    target_compile_options("${target}" PRIVATE "$<${enabled}:-g>")
    set(file "$<TARGET_FILE:${target}>")
    if(kind STREQUAL "STATIC_LIBRARY")
        # Keep the original DWARF for the final link. Measure the compact copy.
        set(output "$<TARGET_FILE_DIR:${target}>/stripped/$<TARGET_FILE_NAME:${target}>")
        set_property(TARGET "${target}" PROPERTY QOTIK_SIZE_FILE "$<IF:${enabled},${output},${file}>")
    elseif(APPLE)
        set(output "${file}.dSYM")
        set_property(TARGET "${target}" PROPERTY QOTIK_DEBUG_FILE
            "${output}/Contents/Resources/DWARF/$<TARGET_FILE_NAME:${target}>")
    else()
        set(output "${file}.debug")
        set_property(TARGET "${target}" PROPERTY QOTIK_DEBUG_FILE "${output}")
    endif()

    if(CMAKE_VERSION VERSION_GREATER_EQUAL 3.15)
        set_property(TARGET "${target}" APPEND PROPERTY ADDITIONAL_CLEAN_FILES "$<${enabled}:${output}>")
    endif()

    get_property(script GLOBAL PROPERTY QOTIK_SYMBOL_SCRIPT)
    set_property(TARGET "${target}" APPEND PROPERTY LINK_DEPENDS "${script}")
    add_custom_command(TARGET "${target}" POST_BUILD
        COMMAND "${CMAKE_COMMAND}" "-Denabled=${enabled}" "-Dfile=${file}" "-Doutput=${output}"
            "-Dkind=${kind}" "-Dapple=${APPLE}" "-Ddsymutil=${QOTIK_DSYMUTIL}"
            "-Dstrip=${CMAKE_STRIP}" "-Dobjcopy=${CMAKE_OBJCOPY}"
            -P "${script}"
        VERBATIM)
endfunction()
