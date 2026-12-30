# clang-format preserves blank lines between independent blocks but may not insert them.
foreach(file IN LISTS files)
    file(READ "${file}" source)
    # Removing a clause must not join an inner closing brace to the next opening brace.
    string(REGEX REPLACE "\n[ \t]*}\n[ \t]*((else|catch)([ \t(]|\n)|while[ \t]*\\([^\n]*\\);)" "\n\n" source "${source}")
    if(source MATCHES "\n[ \t]*}(;|\\)+;)?\n[ \t]*[A-Za-z_~/{][^\n]*")
        message(FATAL_ERROR "${file} needs a blank line after the block at${CMAKE_MATCH_0}")
    endif()
endforeach()
