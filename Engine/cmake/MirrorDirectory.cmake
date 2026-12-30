# Mirrors SRC into DST with robocopy /MIR: copies only new or changed files
# (by size and timestamp) and deletes files in DST that no longer exist in SRC.
#
# Usage: cmake -DSRC=<dir> -DDST=<dir> -P MirrorDirectory.cmake
#
# robocopy's exit code is a bit field: 0-7 mean success (1 = files copied,
# 2 = extra files removed, 4 = mismatches), 8 or above means a failure.
# CMake would treat any non-zero code as an error, hence this wrapper.

foreach(var SRC DST)
    if(NOT DEFINED ${var})
        message(FATAL_ERROR "MirrorDirectory: ${var} not set")
    endif()
endforeach()

if(NOT IS_DIRECTORY "${SRC}")
    message(FATAL_ERROR "MirrorDirectory: source dir not found: ${SRC}")
endif()

find_program(ROBOCOPY robocopy HINTS "$ENV{SystemRoot}/System32" REQUIRED)

# robocopy wants native paths, and a trailing backslash would escape the
# closing quote of the argument, so strip any trailing separator first.
foreach(var SRC DST)
    string(REGEX REPLACE "[/\\\\]+$" "" path "${${var}}")
    cmake_path(NATIVE_PATH path NORMALIZE ${var}_native)
endforeach()

execute_process(
    COMMAND "${ROBOCOPY}" "${SRC_native}" "${DST_native}"
            /MIR            # mirror: copy changed, delete extras
            /R:2 /W:1       # default retry is 1M times x 30s; fail fast instead
            /NP /NJH /NJS /NDL /NFL  # silent on success
    RESULT_VARIABLE rc
    OUTPUT_VARIABLE out
    ERROR_VARIABLE out
)

if(NOT rc MATCHES "^[0-9]+$" OR rc GREATER_EQUAL 8)
    message(FATAL_ERROR
        "MirrorDirectory: robocopy failed (code ${rc}) mirroring\n"
        "  ${SRC_native}\n  -> ${DST_native}\n${out}")
endif()
