# MSVC: read and write sources as UTF-8, and drop /RTC1 from Debug when ASan is on,
# because the two cannot be combined.
if(MSVC)
    add_compile_options(/utf-8)
    if(ENABLE_SANITIZERS)
        foreach(lang C CXX)
            string(REGEX REPLACE "/RTC[1csu]*" "" CMAKE_${lang}_FLAGS_DEBUG "${CMAKE_${lang}_FLAGS_DEBUG}")
        endforeach()
    endif()
endif()

# project_setup_target(<target>)
# Gives a target of ours the shared warnings, the Debug sanitizers if enabled, a folder layout in
# Solution Explorer that mirrors src/, and an entry in the clangd database.
# Only for our own targets: vcpkg builds the dependencies with its own flags.
function(project_setup_target target)
    if(MSVC)
        # /W4 covers shadowing (C4456-C4459) and most conversions; the rest are opt-in warnings:
        # C4242/C4254 narrowing conversions, C4263 hidden virtual, C4265 non-virtual dtor,
        # C5262 implicit fallthrough. There is no -Wold-style-cast equivalent (clang-tidy covers it).
        target_compile_options(${target} PRIVATE
            /W4
            /permissive-
            /w14242
            /w14254
            /w14263
            /w14265
            /w15262
        )
    else()
        target_compile_options(${target} PRIVATE
            -Wall
            -Wextra
            -Wpedantic
            -Wshadow
            -Wconversion
            -Wnon-virtual-dtor
            -Wold-style-cast
            -Woverloaded-virtual
            -Wnull-dereference
            -Wimplicit-fallthrough
        )
    endif()

    if(WARNINGS_AS_ERRORS)
        target_compile_options(${target} PRIVATE $<IF:$<BOOL:${MSVC}>,/WX,-Werror>)
    endif()

    if(ENABLE_SANITIZERS)
        if(MSVC)
            # MSVC has ASan but no UBSan. ASan does not work with incremental linking.
            target_compile_options(${target} PRIVATE $<$<CONFIG:Debug>:/fsanitize=address>)
            target_link_options(${target} PRIVATE $<$<CONFIG:Debug>:/INCREMENTAL:NO>)
        else()
            target_compile_options(${target} PRIVATE
                $<$<CONFIG:Debug>:-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer>
            )
            target_link_options(${target} PRIVATE $<$<CONFIG:Debug>:-fsanitize=address,undefined>)
        endif()
    endif()

    # Solution Explorer filters follow the folders under src/.
    get_target_property(sources ${target} SOURCES)
    get_target_property(source_dir ${target} SOURCE_DIR)
    source_group(TREE "${source_dir}/src" FILES ${sources})

    set_property(GLOBAL APPEND PROPERTY PROJECT_CLANGD_TARGETS ${target})
endfunction()
