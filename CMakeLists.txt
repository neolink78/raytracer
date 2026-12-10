cmake_minimum_required(VERSION 3.25)
project(raytracer LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Warnings shared by every target
add_library(raytracer_warnings INTERFACE)
if(MSVC)
    target_compile_options(raytracer_warnings INTERFACE /W4)
else()
    target_compile_options(raytracer_warnings INTERFACE -Wall -Wextra -Wpedantic)
endif()

# LodePNG writes our PNG files (ADR 0011). It is pinned to a commit: the project has no releases.
include(FetchContent)
FetchContent_Declare(
    lodepng
    GIT_REPOSITORY https://github.com/lvandeve/lodepng.git
    GIT_TAG 7b2893e35891c0c85bee5595caafaf3c2044b409
)
FetchContent_MakeAvailable(lodepng)
add_library(lodepng STATIC ${lodepng_SOURCE_DIR}/lodepng.cpp)
target_include_directories(lodepng PUBLIC ${lodepng_SOURCE_DIR})

# stb_image_write writes our JPEG files, and stb_image reads them back in the tests (ADR 0015).
# It is header-only and pinned to a commit: the project has no releases. SYSTEM keeps our warning
# flags away from its code.
FetchContent_Declare(
    stb
    GIT_REPOSITORY https://github.com/nothings/stb.git
    GIT_TAG 6b5799bae8a1fe3792691ef4b72ae26434c3e799
)
FetchContent_MakeAvailable(stb)
add_library(stb INTERFACE)
target_include_directories(stb SYSTEM INTERFACE ${stb_SOURCE_DIR})

# nlohmann/json reads our scene files (ADR 0021). It is header-only and pinned to a release: we
# fetch the release's archive (about 100 KB) instead of cloning the repository (about 190 MB), and
# the hash checks that the archive is the one we chose. SYSTEM keeps our warning flags away from
# its code.
FetchContent_Declare(
    nlohmann_json
    URL https://github.com/nlohmann/json/releases/download/v3.12.0/json.tar.xz
    URL_HASH SHA256=42f6e95cad6ec532fd372391373363b62a14af6d771056dbfc86160e6dfff7aa
    SYSTEM
)
FetchContent_MakeAvailable(nlohmann_json)

find_package(Threads REQUIRED)

# The code lives in a library so that both the program and the tests use it
add_library(raytracer_core
    src/math/vector.cpp
    src/colour/colour.cpp
    src/geometry/ray.cpp
    src/geometry/sphere.cpp
    src/geometry/plane.cpp
    src/geometry/triangle.cpp
    src/geometry/mesh.cpp
    src/geometry/box.cpp
    src/render/camera.cpp
    src/render/trace.cpp
    src/image/image.cpp
    src/material/material.cpp
    src/model/obj_reader.cpp
    src/scene/scene.cpp
    src/scenefile/scene_file.cpp
    src/output/png_saver.cpp
    src/output/jpeg_saver.cpp
    src/farm/tiles.cpp
    src/farm/task_queue.cpp
)
target_include_directories(raytracer_core PUBLIC src)
target_link_libraries(raytracer_core PUBLIC Threads::Threads PRIVATE raytracer_warnings lodepng stb nlohmann_json::nlohmann_json)

add_executable(raytracer src/main.cpp)
target_link_libraries(raytracer PRIVATE raytracer_core raytracer_warnings)

# The worker of the farm talks to the controller with POSIX sockets (ADR 0026): it is not built on
# Windows, where the client does not run it.
if(NOT WIN32)
    target_sources(raytracer_core PRIVATE
        src/net/connection.cpp
        src/protocol/frame.cpp
        src/protocol/message.cpp
        src/worker/worker.cpp
    )
    add_executable(worker src/worker_main.cpp)
    target_link_libraries(worker PRIVATE raytracer_core raytracer_warnings)
endif()

# The run target renders our demo scene (ADR 0022); make run can choose another with SCENE=...
add_custom_target(run
    COMMAND raytracer ${CMAKE_SOURCE_DIR}/scenes/demo.json
    DEPENDS raytracer
    USES_TERMINAL
)

option(RAYTRACER_BUILD_TESTS "Build the tests" ON)
if(RAYTRACER_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
