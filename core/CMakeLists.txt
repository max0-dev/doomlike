# core: the library with the actual code. The editor (and later tests) link it.
file(GLOB_RECURSE CORE_SOURCES
    CONFIGURE_DEPENDS
    ${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/*.h
)

add_library(core STATIC ${CORE_SOURCES}
    src/Scene/FreeLook3D.cpp)
project_setup_target(core)

find_package(fmt CONFIG REQUIRED)
find_package(spdlog CONFIG REQUIRED)
find_package(glfw3 CONFIG REQUIRED)
find_package(GLEW CONFIG REQUIRED)
find_package(Stb REQUIRED)
find_package(glm CONFIG REQUIRED)
find_package(assimp CONFIG REQUIRED)
find_package(glslang CONFIG REQUIRED)
find_package(earcut_hpp CONFIG REQUIRED)

target_include_directories(core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src/include)
target_include_directories(core PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)

target_include_directories(core PRIVATE ${Stb_INCLUDE_DIR})
target_compile_definitions(core PUBLIC $<$<CONFIG:Debug,RelWithDebInfo>:DOOMLIKE_DEBUG>)

target_link_libraries(core PUBLIC
    fmt::fmt
    spdlog::spdlog
    glfw
    GLEW::GLEW
    glm::glm
    assimp::assimp
    glslang::glslang
    glslang::glslang-default-resource-limits
    glslang::SPIRV
    earcut_hpp::earcut_hpp
)
