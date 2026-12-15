# DTEngine helpers for projects that consume the engine via add_subdirectory().

# dtengine_setup_target(<target> [ASSETS <dir>])
#
# Mirrors the engine's resources/ folder (and, if given, the game's assets
# folder) next to <target>'s output file, as resources/ and assets/.
# Runs on every build so edited shaders/images are refreshed without a relink,
# but uses robocopy /MIR (see MirrorDirectory.cmake): only new or changed files
# are copied and files deleted from the source are deleted from the output.
# Windows only.
# A relative ASSETS path is resolved against the caller's CMakeLists directory.
# The destination names (resources/, assets/) are the ones Engine.cpp expects.
function(dtengine_setup_target target)
    cmake_parse_arguments(PARSE_ARGV 1 ARG "" "ASSETS" "")

    if(NOT WIN32)
        message(FATAL_ERROR "dtengine_setup_target: Windows only (uses robocopy)")
    endif()
    if(NOT TARGET ${target})
        message(FATAL_ERROR "dtengine_setup_target: '${target}' is not a target")
    endif()
    if(ARG_UNPARSED_ARGUMENTS)
        message(FATAL_ERROR "dtengine_setup_target: unknown arguments: ${ARG_UNPARSED_ARGUMENTS}")
    endif()

    set(out_dir "$<TARGET_FILE_DIR:${target}>")

    # CMAKE_CURRENT_FUNCTION_LIST_DIR is this file's dir, not the caller's
    set(mirror_script "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/MirrorDirectory.cmake")
    set(resources_src "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../resources")
    cmake_path(NORMAL_PATH resources_src)

    set(commands
        COMMAND ${CMAKE_COMMAND}
            "-DSRC=${resources_src}" "-DDST=${out_dir}/resources"
            -P "${mirror_script}"
    )

    if(DEFINED ARG_ASSETS)
        cmake_path(ABSOLUTE_PATH ARG_ASSETS
            BASE_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
            NORMALIZE
            OUTPUT_VARIABLE assets_src
        )
        if(NOT IS_DIRECTORY "${assets_src}")
            message(FATAL_ERROR "dtengine_setup_target: ASSETS dir not found: ${assets_src}")
        endif()

        list(APPEND commands
            COMMAND ${CMAKE_COMMAND}
                "-DSRC=${assets_src}" "-DDST=${out_dir}/assets"
                -P "${mirror_script}"
        )
    endif()

    add_custom_target(${target}_copy_resources ALL
        ${commands}
        COMMENT "Mirroring resources/assets for ${target}"
        VERBATIM
    )
    add_dependencies(${target} ${target}_copy_resources)
endfunction()
