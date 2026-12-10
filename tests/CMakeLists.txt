include(FetchContent)

FetchContent_Declare(
    Catch2
    GIT_REPOSITORY https://github.com/catchorg/Catch2.git
    GIT_TAG v3.8.1
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(Catch2)

add_executable(raytracer_tests
    test_helpers.cpp
    math/test_vector.cpp
    colour/test_colour.cpp
    geometry/test_ray.cpp
    geometry/test_sphere.cpp
    geometry/test_plane.cpp
    geometry/test_triangle.cpp
    geometry/test_mesh.cpp
    geometry/test_box.cpp
    render/test_camera.cpp
    render/test_trace.cpp
    image/test_image.cpp
    material/test_material.cpp
    model/test_obj_reader.cpp
    scene/test_scene.cpp
    scenefile/test_scene_file.cpp
    output/test_png_saver.cpp
    output/test_jpeg_saver.cpp
    farm/test_tiles.cpp
    farm/test_task_queue.cpp
)
# The tests of the worker use POSIX sockets, as the worker does (ADR 0026).
if(NOT WIN32)
    target_sources(raytracer_tests PRIVATE
        net/listener.cpp
        net/test_connection.cpp
        protocol/test_frame.cpp
        protocol/test_message.cpp
        worker/test_worker.cpp
    )
endif()
target_include_directories(raytracer_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(raytracer_tests PRIVATE raytracer_core raytracer_warnings lodepng stb Catch2::Catch2WithMain)

include(Catch)
catch_discover_tests(raytracer_tests)
