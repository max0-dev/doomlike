# The Visual Studio generators do not write compile_commands.json (CMAKE_EXPORT_COMPILE_COMMANDS
# only works with Ninja and Makefiles), so for them this file writes one by hand into the build
# folder (build/<preset>/clangd/<Config>/compile_commands.json, one per config), from the same
# target properties the .vcxproj files are made from. .clangd points clangd at the Debug one.
# It is rewritten on every configure, including the re-runs VS does by itself (ZERO_CHECK) after
# a CMakeLists.txt change, so clangd stays in sync with the solution.
#
# The commands use cl.exe syntax; clangd sees "cl.exe" and parses them as clang-cl, which also
# finds the MSVC and Windows SDK headers by itself.
# Not covered: per-source-file properties, and values containing quotes or backslashes
# (e.g. FOO="bar"), which would need JSON escaping.

# project_write_clangd_database()
# Call once at the end of the top-level CMakeLists.txt, after every project_setup_target().
function(project_write_clangd_database)
    if(NOT CMAKE_GENERATOR MATCHES "^Visual Studio")
        return()
    endif()

    separate_arguments(base_flags WINDOWS_COMMAND "${CMAKE_CXX_FLAGS}")
    foreach(cfg IN LISTS CMAKE_CONFIGURATION_TYPES)
        string(TOUPPER "${cfg}" cfg_upper)
        separate_arguments(cfg_flags WINDOWS_COMMAND "${CMAKE_CXX_FLAGS_${cfg_upper}}")
        foreach(flag IN LISTS cfg_flags)
            list(APPEND base_flags "$<$<CONFIG:${cfg}>:${flag}>")
        endforeach()
    endforeach()
    # The VS generator turns the runtime library into a .vcxproj property rather than a flag.
    list(APPEND base_flags "$<IF:$<CONFIG:Debug>,/MDd,/MD>")

    get_property(targets GLOBAL PROPERTY PROJECT_CLANGD_TARGETS)
    set(entries "")
    foreach(target IN LISTS targets)
        set(args "\"cl.exe\"")
        foreach(flag IN LISTS base_flags)
            string(APPEND args "$<$<BOOL:${flag}>:, \"${flag}\">")
        endforeach()
        string(APPEND args ", \"/std:c++$<TARGET_PROPERTY:${target},CXX_STANDARD>\"")

        # Reading these through $<TARGET_PROPERTY> includes what linked targets pass on
        # (e.g. core's public include folder, vcpkg packages' include folders).
        set(incs "$<TARGET_PROPERTY:${target},INCLUDE_DIRECTORIES>")
        set(defs "$<TARGET_PROPERTY:${target},COMPILE_DEFINITIONS>")
        set(opts "$<TARGET_PROPERTY:${target},COMPILE_OPTIONS>")
        string(APPEND args "$<$<BOOL:${incs}>:, \"/I$<JOIN:${incs},\", \"/I>\">")
        string(APPEND args "$<$<BOOL:${defs}>:, \"/D$<JOIN:${defs},\", \"/D>\">")
        string(APPEND args "$<$<BOOL:${opts}>:, \"$<JOIN:${opts},\", \">\">")

        get_target_property(sources ${target} SOURCES)
        get_target_property(source_dir ${target} SOURCE_DIR)
        foreach(src IN LISTS sources)
            if(NOT src MATCHES "\\.(c|cc|cpp|cxx)$")
                continue()
            endif()
            cmake_path(ABSOLUTE_PATH src BASE_DIRECTORY "${source_dir}" NORMALIZE)
            if(entries)
                string(APPEND entries ",\n")
            endif()
            string(APPEND entries
                "  {\n"
                "    \"directory\": \"${CMAKE_BINARY_DIR}\",\n"
                "    \"file\": \"${src}\",\n"
                "    \"arguments\": [${args}, \"/c\", \"${src}\"]\n"
                "  }"
            )
        endforeach()
    endforeach()

    file(GENERATE
        OUTPUT "${CMAKE_BINARY_DIR}/clangd/$<CONFIG>/compile_commands.json"
        CONTENT "[\n${entries}\n]\n"
        # file(GENERATE) runs once per config and enabled language (CXX, and RC on Windows);
        # options like vcpkg's $<$<COMPILE_LANGUAGE:CXX>:/utf-8> differ between them.
        CONDITION $<COMPILE_LANGUAGE:CXX>
    )
endfunction()
