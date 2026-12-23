file(GLOB_RECURSE PLATFORM_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/*.h"
)

# Excluye codigo especifico de Windows del glob general para evitar duplicados o errores en Linux
list(FILTER PLATFORM_SOURCES EXCLUDE REGEX ".*/windows/.*")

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
    )
endif()

target_link_libraries(puzzle_platform
    PRIVATE
        puzzle_options
    PUBLIC
        puzzle_core
        glad
        glfw
        OpenGL::GL
)