cmake_minimum_required(VERSION 3.20)
project(PuzzleEngine VERSION 0.1.0 LANGUAGES C CXX)

# ========================================================================= #
# Configuracion general y tipo de compilacion por defecto
# ========================================================================= #

if(NOT CMAKE_CONFIGURATION_TYPES AND NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE "Debug" CACHE STRING "Tipo de compilacion (Debug, Release, RelWithDebInfo)" FORCE)
    set_property(CACHE CMAKE_BUILD_TYPE PROPERTY STRINGS "Debug" "Release" "RelWithDebInfo")
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Directorios de salida
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/bin")
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_DEBUG "${CMAKE_SOURCE_DIR}/bin")
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_RELEASE "${CMAKE_SOURCE_DIR}/bin")

# ========================================================================= #
# Opciones configurables del motor
# ========================================================================= #

option(PUZZLE_ENABLE_WARNINGS  "Habilita advertencias recomendadas del compilador" OFF)
option(PUZZLE_ENABLE_LTO       "Habilita Link-Time Optimization en Release"         OFF)
option(PUZZLE_HIDE_CONSOLE     "Oculta la consola de Windows en Release"           OFF)

# ========================================================================= #
# Target central de banderas compartidas (todos los modulos se enlazan aqui)
# ========================================================================= #

add_library(puzzle_options INTERFACE)
target_compile_features(puzzle_options INTERFACE cxx_std_20)

# Macros globales segun configuracion
target_compile_definitions(puzzle_options INTERFACE
    $<$<CONFIG:Debug>:PUZZLE_DEBUG=1>
    $<$<CONFIG:Release>:PUZZLE_RELEASE=1;NDEBUG>
    $<$<CONFIG:RelWithDebInfo>:PUZZLE_RELEASE=1;NDEBUG>
)

# Banderas de compilacion por compilador y configuracion
if(MSVC)
    target_compile_options(puzzle_options INTERFACE
        $<$<CONFIG:Debug>:/Od /Zi>
        $<$<CONFIG:Release>:/O2 /Oi /Ot>
        $<$<BOOL:${PUZZLE_ENABLE_WARNINGS}>:/W4>
    )
else()
    # GCC / MinGW / Clang
    target_compile_options(puzzle_options INTERFACE
        $<$<CONFIG:Debug>:-O0 -g>
        $<$<CONFIG:Release>:-O3>
        $<$<CONFIG:RelWithDebInfo>:-O2 -g>
        $<$<BOOL:${PUZZLE_ENABLE_WARNINGS}>:-Wall -Wextra -Wpedantic>
    )
endif()

# Link-Time Optimization opcional en Release
if(PUZZLE_ENABLE_LTO)
    include(CheckIPOSupported)
    check_ipo_supported(RESULT _ipo_supported OUTPUT _ipo_error)
    if(_ipo_supported)
        set(CMAKE_INTERPROCEDURAL_OPTIMIZATION_RELEASE ON)
    else()
        message(WARNING "[PuzzleEngine] LTO no soportado: ${_ipo_error}")
    endif()
endif()

# ========================================================================= #
# Dependencias externas
# ========================================================================= #

include(FetchContent)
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

FetchContent_Declare(
    glm
    GIT_REPOSITORY https://github.com/g-truc/glm.git
    GIT_TAG        1.0.1
)
FetchContent_MakeAvailable(glm)

add_library(glad STATIC external/glad/src/glad.c)
target_include_directories(glad PUBLIC external/glad/include)

# ========================================================================= #
# Subdirectorios del motor
# ========================================================================= #

add_subdirectory(core)
add_subdirectory(globals)
add_subdirectory(classes)
add_subdirectory(script)
add_subdirectory(modules)
add_subdirectory(platform)
add_subdirectory(editor)
add_subdirectory(main)

# ========================================================================= #
# Enlace final del ejecutable PuzzleEngine
# ========================================================================= #

if(TARGET Freetype::Freetype)
    target_link_libraries(${PROJECT_NAME} PRIVATE Freetype::Freetype)
elseif(FREETYPE_FOUND OR FREETYPE_LIBRARIES)
    target_include_directories(${PROJECT_NAME} PRIVATE ${FREETYPE_INCLUDE_DIRS})
    target_link_libraries(${PROJECT_NAME} PRIVATE ${FREETYPE_LIBRARIES})
endif()

if(WIN32 AND NOT MSVC)
    # Incrusta libgcc, libstdc++ y winpthreads dentro del ejecutable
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