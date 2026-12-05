cmake_minimum_required(VERSION 4.4)

project(windowC C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)

if(WIN32)
    set(GLFW_WINDOWS_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/third_party/glfw-win64" CACHE PATH "Windows GLFW static package")
    add_library(glfw STATIC IMPORTED)
    set_target_properties(glfw PROPERTIES
        IMPORTED_LOCATION "${GLFW_WINDOWS_ROOT}/lib/libglfw3.a"
        INTERFACE_INCLUDE_DIRECTORIES "${GLFW_WINDOWS_ROOT}/include")
    add_library(windowc_gl STATIC third_party/glad/src/gl.c)
    target_include_directories(windowc_gl PUBLIC third_party/glad/include)
    target_link_libraries(windowc_gl PUBLIC opengl32 gdi32 user32 shell32)
else()
    list(APPEND CMAKE_PREFIX_PATH "/opt/homebrew")
    find_package(glfw3 REQUIRED)
    find_package(OpenGL REQUIRED)
    add_library(windowc_gl INTERFACE)
    target_link_libraries(windowc_gl INTERFACE OpenGL::GL)
endif()

# Source files
add_executable(windowC
        main.c
        engine.c
        graphics.c
        gpu_renderer.c
        game.c
        importer.c
        importer.h
        assets/objects.c
        assets/objects.h
)

# Link libraries
target_link_libraries(windowC PRIVATE
        glfw
        windowc_gl
        m
)

# Suppress macOS OpenGL deprecation warnings
target_compile_definitions(windowC PRIVATE
        GL_SILENCE_DEPRECATION
        WINDOWC_SHADER_DIR="${CMAKE_CURRENT_SOURCE_DIR}/shaders"
        WINDOWC_ASSETS_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets"
)

# Optional real-context regression test (uses a hidden GLFW window).
option(WINDOWC_BUILD_GPU_TESTS "Build the GPU renderer regression test" OFF)
if(WINDOWC_BUILD_GPU_TESTS)
    enable_testing()
    add_executable(gpu_renderer_test tests/gpu_test.c engine.c gpu_renderer.c)
    target_include_directories(gpu_renderer_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
    target_compile_definitions(gpu_renderer_test PRIVATE
        GL_SILENCE_DEPRECATION
        WINDOWC_SHADER_DIR="${CMAKE_CURRENT_SOURCE_DIR}/shaders"
    )
    target_link_libraries(gpu_renderer_test PRIVATE glfw windowc_gl m)
    add_test(NAME gpu_renderer COMMAND gpu_renderer_test)
endif()

if(WIN32)
    set_target_properties(windowC PROPERTIES OUTPUT_NAME program)
    if(MINGW)
        target_link_options(windowC PRIVATE -static)
    endif()
    add_custom_command(TARGET windowC POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_CURRENT_SOURCE_DIR}/assets" "$<TARGET_FILE_DIR:windowC>/assets"
        COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_CURRENT_SOURCE_DIR}/shaders" "$<TARGET_FILE_DIR:windowC>/shaders")
endif()
