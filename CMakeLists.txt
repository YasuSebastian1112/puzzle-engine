cmake_minimum_required(VERSION 3.20)
project(PuzzleEngine VERSION 0.2.0 LANGUAGES C CXX)

# ========================================================================= #
# configuracion general y tipo de compilacion por defecto
# ========================================================================= #

if(NOT CMAKE_CONFIGURATION_TYPES AND NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE "Debug" CACHE STRING "Tipo de compilacion (Debug, Release, RelWithDebInfo)" FORCE)
    set_property(CACHE CMAKE_BUILD_TYPE PROPERTY STRINGS "Debug" "Release" "RelWithDebInfo")
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# directorios de salida para el editor cuando se compila como proyecto raiz
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/bin")
    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_DEBUG "${CMAKE_SOURCE_DIR}/bin")
    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_RELEASE "${CMAKE_SOURCE_DIR}/bin")
endif()

# ========================================================================= #
# opciones configurables del motor
# ========================================================================= #

option(PUZZLE_BUILD_EDITOR     "Compila el editor de Puzzle Engine"                ON)
option(PUZZLE_ENABLE_WARNINGS  "Habilita advertencias recomendadas del compilador" OFF)
option(PUZZLE_ENABLE_LTO       "Habilita Link-Time Optimization en Release"         OFF)
option(PUZZLE_HIDE_CONSOLE     "Oculta la consola de Windows en Release"           OFF)

# el editor es exclusivo de escritorio; en WebAssembly solo se compila el runtime
if(EMSCRIPTEN)
    set(PUZZLE_BUILD_EDITOR OFF CACHE BOOL "Editor deshabilitado en WebAssembly" FORCE)
endif()

# ========================================================================= #
# target central de banderas compartidas
# ========================================================================= #

add_library(puzzle_options INTERFACE)
target_compile_features(puzzle_options INTERFACE cxx_std_20)

# expone la raiz del motor y external/stb a todos los modulos aunque se compile como subproyecto
target_include_directories(puzzle_options INTERFACE
    "${CMAKE_CURRENT_SOURCE_DIR}"
    "${CMAKE_CURRENT_SOURCE_DIR}/external/stb"
)

# macros globales segun configuracion y ruta raiz del motor para el sdk
target_compile_definitions(puzzle_options INTERFACE
    PUZZLE_ENGINE_ROOT="${CMAKE_CURRENT_SOURCE_DIR}"
    $<$<BOOL:${PUZZLE_BUILD_EDITOR}>:PUZZLE_BUILD_EDITOR=1>
    $<$<CONFIG:Debug>:PUZZLE_DEBUG=1>
    $<$<CONFIG:Release>:PUZZLE_RELEASE=1;NDEBUG>
    $<$<CONFIG:RelWithDebInfo>:PUZZLE_RELEASE=1;NDEBUG>
)

# evita que <windows.h> defina las macros min/max y rompa std::min/std::max en MSVC
if(WIN32)
    target_compile_definitions(puzzle_options INTERFACE
        NOMINMAX
        WIN32_LEAN_AND_MEAN
    )
endif()

# habilita headers de GLFW3 y FreeType integrados en Emscripten para todos los modulos
if(EMSCRIPTEN)
    target_compile_options(puzzle_options INTERFACE
        -sUSE_GLFW=3
        -sUSE_FREETYPE=1
    )
endif()

if(MSVC)
    target_compile_options(puzzle_options INTERFACE
        $<$<CONFIG:Debug>:/Od /Zi>
        $<$<CONFIG:Release>:/O2 /Oi /Ot>
        $<$<BOOL:${PUZZLE_ENABLE_WARNINGS}>:/W4>
    )
else()
    # gcc / mingw / clang / em++
    target_compile_options(puzzle_options INTERFACE
        $<$<CONFIG:Debug>:-O0 -g>
        $<$<CONFIG:Release>:-O3>
        $<$<CONFIG:RelWithDebInfo>:-O2 -g>
        $<$<BOOL:${PUZZLE_ENABLE_WARNINGS}>:-Wall -Wextra -Wpedantic>
    )
endif()

if(PUZZLE_ENABLE_LTO AND NOT EMSCRIPTEN)
    include(CheckIPOSupported)
    check_ipo_supported(RESULT _ipo_supported OUTPUT _ipo_error)
    if(_ipo_supported)
        set(CMAKE_INTERPROCEDURAL_OPTIMIZATION_RELEASE ON)
    else()
        message(WARNING "[PuzzleEngine] LTO no soportado: ${_ipo_error}")
    endif()
endif()

# ========================================================================= #
# dependencias externas
# ========================================================================= #

include(FetchContent)

FetchContent_Declare(
    glm
    GIT_REPOSITORY https://github.com/g-truc/glm.git
    GIT_TAG        1.0.1
)
FetchContent_MakeAvailable(glm)

# en escritorio se cargan OpenGL, FreeType, GLFW y GLAD nativos;
# en Emscripten se resuelven con WebGL2 y puertos integrados de emsdk
if(NOT EMSCRIPTEN)
    find_package(OpenGL REQUIRED)
    find_package(Freetype QUIET)

    FetchContent_Declare(
        glfw
        GIT_REPOSITORY https://github.com/glfw/glfw.git
        GIT_TAG        3.4
    )
    set(GLFW_BUILD_DOCS     OFF CACHE BOOL "" FORCE)
    set(GLFW_BUILD_TESTS    OFF CACHE BOOL "" FORCE)
    set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(glfw)

    add_library(glad STATIC "${CMAKE_CURRENT_SOURCE_DIR}/external/glad/src/glad.c")
    target_include_directories(glad PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/external/glad/include")
endif()

# ========================================================================= #
# subdirectorios del runtime (siempre disponibles para juegos y editor)
# ========================================================================= #

add_subdirectory(core)
add_subdirectory(globals)
add_subdirectory(classes)
add_subdirectory(script)
add_subdirectory(modules)
add_subdirectory(platform)

# target unificado que consumen los proyectos de juego via PuzzleSDK.cmake
add_library(puzzle_runtime INTERFACE)
target_link_libraries(puzzle_runtime INTERFACE
    puzzle_core
    puzzle_globals
    puzzle_classes
    puzzle_script
    puzzle_modules
    puzzle_platform
    glm::glm
    puzzle_options
)

if(EMSCRIPTEN)
    target_link_options(puzzle_runtime INTERFACE
        -sUSE_GLFW=3
        -sUSE_WEBGL2=1
        -sFULL_ES3=1
        -sUSE_FREETYPE=1
        -sALLOW_MEMORY_GROWTH=1
    )
else()
    target_link_libraries(puzzle_runtime INTERFACE
        glfw
        glad
        OpenGL::GL
    )

    if(TARGET Freetype::Freetype)
        target_link_libraries(puzzle_runtime INTERFACE Freetype::Freetype)
    elseif(FREETYPE_FOUND OR FREETYPE_LIBRARIES)
        target_include_directories(puzzle_runtime INTERFACE ${FREETYPE_INCLUDE_DIRS})
        target_link_libraries(puzzle_runtime INTERFACE ${FREETYPE_LIBRARIES})
    endif()
endif()

# ========================================================================= #
# editor y ejecutable principal (solo cuando PUZZLE_BUILD_EDITOR=ON)
# ========================================================================= #

if(PUZZLE_BUILD_EDITOR)
    add_subdirectory(editor)
    add_subdirectory(main)

    if(TARGET Freetype::Freetype)
        target_link_libraries(${PROJECT_NAME} PRIVATE Freetype::Freetype)
    elseif(FREETYPE_FOUND OR FREETYPE_LIBRARIES)
        target_include_directories(${PROJECT_NAME} PRIVATE ${FREETYPE_INCLUDE_DIRS})
        target_link_libraries(${PROJECT_NAME} PRIVATE ${FREETYPE_LIBRARIES})
    endif()

    if(WIN32 AND NOT MSVC)
        # incrusta libgcc, libstdc++ y winpthreads dentro del ejecutable
        target_link_options(${PROJECT_NAME} PRIVATE
            -static
            -static-libgcc
            -static-libstdc++
            $<$<CONFIG:Release>:-s>
        )
        if(PUZZLE_HIDE_CONSOLE)
            target_link_options(${PROJECT_NAME} PRIVATE $<$<CONFIG:Release>:-mwindows>)
        endif()
    endif()
endif()