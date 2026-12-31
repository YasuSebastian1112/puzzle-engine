file(GLOB_RECURSE PLATFORM_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/*.h"
)

# Excluye codigo especifico de plataforma del glob general para evitar duplicados o errores
list(FILTER PLATFORM_SOURCES EXCLUDE REGEX ".*/(windows|linux)/.*")

add_library(puzzle_platform STATIC ${PLATFORM_SOURCES})

target_include_directories(puzzle_platform PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_SOURCE_DIR}
)

if(WIN32)
    file(GLOB_RECURSE PLATFORM_WIN_SOURCES CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/windows/*.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/windows/*.h"
    )
    target_sources(puzzle_platform PRIVATE ${PLATFORM_WIN_SOURCES})
    target_link_libraries(puzzle_platform PRIVATE
        comctl32
        psapi
        winmm
        shell32
    )
elseif(UNIX AND NOT APPLE AND NOT EMSCRIPTEN)
    file(GLOB_RECURSE PLATFORM_LINUX_SOURCES CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/linux/*.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/linux/*.h"
    )
    target_sources(puzzle_platform PRIVATE ${PLATFORM_LINUX_SOURCES})
    target_link_libraries(puzzle_platform PRIVATE
        ${CMAKE_DL_LIBS}
    )
endif()

target_link_libraries(puzzle_platform
    PRIVATE
        puzzle_options
    PUBLIC
        puzzle_core
)

# En escritorio enlaza glad, glfw y OpenGL; en Emscripten se proveen mediante flags de WebGL2/GLFW
if(NOT EMSCRIPTEN)
    target_link_libraries(puzzle_platform PUBLIC
        glad
        glfw
        OpenGL::GL
    )
endif()