cmake_minimum_required(VERSION 3.16)
project(quantum_atom LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(SOURCES
    src/app/main.cpp
    src/app/app.cpp
    src/app/callbacks.cpp
    src/color/heatmap.cpp
    src/gfx/camera.cpp
    src/gfx/engine.cpp
    src/gfx/mesh.cpp
    src/gfx/shaders.cpp
    src/math/special_functions.cpp
    src/math/wavefunction.cpp
    src/sim/particle_system.cpp
)

add_executable(quantum_atom ${SOURCES})

# Resolves #include "app/app.h", "gfx/engine.h", and <glm/glm.hpp>
target_include_directories(quantum_atom PRIVATE src)

if(EMSCRIPTEN)
    set_target_properties(quantum_atom PROPERTIES SUFFIX ".html")
    target_link_options(quantum_atom PRIVATE
        "-sUSE_GLFW=3"
        "-sUSE_WEBGL2=1"
        "-sFULL_ES3=1"
        "-sALLOW_MEMORY_GROWTH=1"
        "-sEXPORTED_RUNTIME_METHODS=['ccall','cwrap']"
    )
else()
    find_package(OpenGL REQUIRED)
    find_package(glfw3 REQUIRED)
    # Remove GLEW below if your gfx/engine.h uses GLAD instead
    find_package(GLEW REQUIRED)

    target_link_libraries(quantum_atom PRIVATE
        OpenGL::GL
        glfw
        GLEW::GLEW
    )
endif()